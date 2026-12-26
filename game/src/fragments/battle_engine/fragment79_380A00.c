#include "enhancements/battle_cards.h" // PORT: summary cards, speed estimates, trainer memory
#include "enhancements/hue_choice.h" // PORT: LZ's shiny choice in battle
#include "mods.h" // PORT: Pokémon from outside the game
#include "global.h"
#include "fragment79.h"
int Port_MoveShow_Camera(int, int); int Port_MoveShow_Motion(int);
#include "arena.h" // PORT: arena mods
u16 Port_ModelAnimEndFrame(const void *curve); // PORT: game/src/3EA20.c (an animation curve's end frame, raw or host data)
#include "port_endian.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 ModelAnim_IsFinished(void*);
void ModelAnim_SetFrame(u8*, s16);
void func_8002B2FC(void);
void func_8003EF70(u8*);
void func_84108CE8(ActivePokemon *);
s32 func_8411E1F8(ActivePokemon *);


extern void func_841112C8(void);
extern void func_84111248();
extern s32 func_8411DC80(u16, s32 *, s32);
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
extern void func_84120BB4(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void func_8410B884(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern u8 *D_84193DD0;
extern void func_8411FEE8(s32);
extern s32 D_841911EC;
extern void func_8410C934(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void func_8410E73C(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern void func_8410B420(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void func_8410EA58(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void func_8411EF20(ActivePokemon *);
// PORT: func_8411EF08 is declared by the port (merge)
extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void func_8410B104(void);
extern void func_8410B578(f32 arg0);
extern void func_8410E878(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);

extern void func_8410D088(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern void func_8410E878(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_ModelDispatch_016(u8 *arg0, ActivePokemon *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    func_8410D088(arg0, arg1);
    func_8410E878(arg0, arg1);
}

extern void func_8410E73C(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
void BattleAnim_ModelDispatch_044(u8 *arg0, void *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    func_8410E73C(arg0, arg1);
}

extern void func_8410B420(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern void func_8410EA58(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s16 arg2);
extern s32 D_841911EC;
void BattleAnim_ModelDispatch_071(u8 *arg0, void *arg1) {
    D_841911E8 = func_8410B330(arg0);
    func_8410EA58(arg0, arg1, D_841911E8->unk_98);
    D_841911E8->stages[D_841911EC].update = D_84184148;
}

void func_8411123C(u8 *arg0, s32 arg1) {}

void func_84111248(void) {
    s32 i;

    for (i = 0; i < 7; i++) {
        D_841911E0->stages[i].update = D_84184148;
    }
}

void func_841112C8(void) {
    s32 i;

    for (i = 0; i < 7; i++) {
        D_841911E4->stages[i].update = D_84184148;
    }
}

void func_84111348(ActivePokemon *arg0, s32 arg1) {
    BattleCameraStepSet *temp_v0;

    temp_v0 = &D_8418414C[arg1];
    D_841911E0->stages[0].update = temp_v0->steps[0];
    D_841911E0->stages[1].update = temp_v0->steps[1];
    D_841911E0->stages[2].update = temp_v0->steps[2];
    D_841911E0->stages[3].update = temp_v0->steps[3];
    D_841911E0->stages[4].update = temp_v0->steps[4];
    D_841911E0->stages[5].update = temp_v0->steps[5];
    D_841911E0->stages[6].update = temp_v0->steps[6];
    D_841911E0->stages[0].context = arg0;
    D_841911E0->stages[1].context = arg0;
    D_841911E0->stages[2].context = arg0;
    D_841911E0->stages[3].context = arg0;
    D_841911E0->stages[4].context = arg0;
    D_841911E0->stages[5].context = arg0;
    D_841911E0->stages[6].context = arg0;
}

void func_841113F8(ActivePokemon *arg0, s32 arg1) {
    BattleCameraStepSet *temp_v0;

    temp_v0 = &D_8418414C[arg1];
    D_841911E4->stages[0].update = temp_v0->steps[0];
    D_841911E4->stages[1].update = temp_v0->steps[1];
    D_841911E4->stages[2].update = temp_v0->steps[2];
    D_841911E4->stages[3].update = temp_v0->steps[3];
    D_841911E4->stages[4].update = temp_v0->steps[4];
    D_841911E4->stages[5].update = temp_v0->steps[5];
    D_841911E4->stages[6].update = temp_v0->steps[6];
    D_841911E4->stages[0].context = arg0;
    D_841911E4->stages[1].context = arg0;
    D_841911E4->stages[2].context = arg0;
    D_841911E4->stages[3].context = arg0;
    D_841911E4->stages[4].context = arg0;
    D_841911E4->stages[5].context = arg0;
    D_841911E4->stages[6].context = arg0;
}

extern Vec3f D_841839C0;
extern Vec3f D_841839CC;
extern void func_8002421C(s32, f32, s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateAudioProjections(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: typed cameras (eye / at were N64 offsets 168 / 180)
    Vec3f origin = D_841839C0;
    Vec3f reference = D_841839CC;
    f32 distance;
    s16 angle;
    s16 pitch;
    f32 reference_distance;
    s16 reference_angle;
    s16 reference_pitch;
    Port_XcheckCamera(1, &arg0->unk_24.fovy, &arg0->unk_60.eye.x, &arg0->unk_60.at.x);
    Port_XcheckCamera(2, &arg1->unk_24.fovy, &arg1->unk_60.eye.x, &arg1->unk_60.at.x);
    func_80037120((u8 *)&D_84191208->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
    func_8002421C(0, (f32)pitch, (s32)distance);
    if (*(u16 *)((u8 *)D_84193DD0 + 4) == 34 || *(u16 *)((u8 *)D_84193DD0 + 4) == 101) {
        if (D_841910E0.unk_00.unk_01 & 16) {
            func_80037120((u8 *)&D_8419120C->displayObject.unk_024, &arg1->unk_60.eye, &distance, &angle, &pitch);
        } else {
            func_80037120((u8 *)&D_8419120C->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
        }
    } else {
        func_80037120((u8 *)&D_8419120C->displayObject.unk_024, &arg0->unk_60.eye, &distance, &angle, &pitch);
    }
    func_8002421C(1, (f32)pitch, (s32)distance);
    if (D_841910E0.unk_00.unk_01 & 16) {
        func_80037120(&arg1->unk_60.at, &arg1->unk_60.eye, &distance, &angle, &pitch);
        func_80037120(&origin, &reference, &reference_distance, &reference_angle, &reference_pitch);
        pitch = reference_pitch - pitch;
        func_80037120(&arg1->unk_60.eye, &reference, &distance, &reference_angle, &reference_pitch);
        func_8002421C(2, (f32)pitch, (s32)distance);
    } else {
        func_80037120(&arg0->unk_60.at, &arg0->unk_60.eye, &distance, &angle, &pitch);
        func_80037120(&origin, &reference, &reference_distance, &reference_angle, &reference_pitch);
        pitch = reference_pitch - pitch;
        func_80037120(&arg0->unk_60.eye, &reference, &distance, &reference_angle, &reference_pitch);
        func_8002421C(2, (f32)pitch, (s32)distance);
    }
}

extern s32 D_841911EC;
void BattleAnim_RunCameraStageCallbacks(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1) { // PORT: typed cameras
    for (D_841911EC = 0; D_841911EC < 7; D_841911EC++) {
        D_841911E0->stages[D_841911EC].update(arg0, D_841911E0->stages[D_841911EC].context);
    }
    for (D_841911EC = 0; D_841911EC < 7; D_841911EC++) {
        D_841911E4->stages[D_841911EC].update(arg1, D_841911E4->stages[D_841911EC].context);
    }
    BattleAnim_UpdateAudioProjections(arg0, arg1);
}

s32 func_84111868(s32 arg0, u8 *arg1, u8 *arg2) {
    extern void func_8410B27C(S1_unk_D_86002F34_00C *arg0, S1_unk_D_86002F34_00C *arg1);
    extern void BattleAnim_RunCameraStageCallbacks(S1_unk_D_86002F34_00C *, S1_unk_D_86002F34_00C *);

    switch (arg0) {
    case 0:
        func_8410B27C(arg1, arg2);
        break;
    case 1:
    case 2:
        BattleAnim_RunCameraStageCallbacks(arg1, arg2);
        break;
    case 3:
        func_8410B2DC(arg1, arg2);
        break;
    }
    return 0;
}

// PORT: main_pool_alloc is declared in main_pool.h
void BattleAnim_AllocateSideObjects(void) {
    D_84191200[0] = main_pool_alloc(sizeof(ActivePokemon), 0); // PORT: was 2040 (0x7F8), the N64 size
    D_84191200[1] = main_pool_alloc(sizeof(ActivePokemon), 0); // PORT: was 2040 (0x7F8), the N64 size
    _bzero(D_84191200[0], sizeof(ActivePokemon));
    _bzero(D_84191200[1], sizeof(ActivePokemon));
    D_84191208 = D_84191200[0];
    D_8419120C = D_84191200[1];
    D_84191208->unk_66C = D_84195208[0];
    D_8419120C->unk_66C = D_84195208[1];
    D_84191208->teamRoster = D_841951F8[0];
    D_84191208->unk_674 = D_84195200[0];
    D_8419120C->teamRoster = D_841951F8[1];
    D_8419120C->unk_674 = D_84195200[1];
    D_84193FA0 = main_pool_alloc(148, 0);
}

extern u16 D_84183BDC[6];
extern u32 func_8003570C(void);
void BattleAnim_SelectCameraPreset(BattleCameraController *arg0, u16 arg1) {
    s32 selector = arg1;
    switch (selector) {
    case 40: arg0->unk_98 = D_84183BDC[func_8003570C() % 6]; break;
    case 41: arg0->unk_98 = D_84183BE8[func_8003570C() % 4]; break;
    case 42: arg0->unk_98 = D_84183BF0[func_8003570C() % 6]; break;
    case 43: arg0->unk_98 = D_84183BFC[func_8003570C() % 4]; break;
    case 44: arg0->unk_98 = D_84183C04[func_8003570C() % 3]; break;
    case 45: arg0->unk_98 = D_84183C0C[func_8003570C() % 3]; break;
    case 46: arg0->unk_98 = D_84183C14[func_8003570C() % 3]; break;
    case 47: arg0->unk_98 = D_84183C1C[func_8003570C() % 3]; break;
    case 48: arg0->unk_98 = D_84183C24[func_8003570C() % 3]; break;
    case 49: arg0->unk_98 = D_84183C2C[func_8003570C() % 4]; break;
    case 50: arg0->unk_98 = D_84183C34[func_8003570C() % 3]; break;
    default: arg0->unk_98 = selector; break;
    }
}

extern void func_841206D0(ActivePokemon *);
// An explicit comparison-fixture clock jump must not alias an actor's cached
// last-render stamp. Preserve animation/event frames and only invalidate the
// update guards, symmetrically with the original reference driver.
void Port_XcheckInvalidateActorAnimationStamps(unsigned clock) {
    ActivePokemon *actors[2] = { D_84191208, D_8419120C };
    s32 i;
    for (i = 0; i < 2; i++) {
        if (actors[i] != NULL) {
            actors[i]->displayObject.unk_040.unk_12 = (u16)(clock - 1);
            actors[i]->displayObject.unk_054.unk_0A = (u16)(clock - 1);
        }
    }
}

void func_84111BEC(ActivePokemon *arg0) {
    // Read-only presentation completion probe; callback reset alone is not an
    // effect-end boundary because particles and effect scripts can outlive it.
    extern void Port_XcheckVisualActorDone(unsigned side);
    if (arg0 == D_84191208 || arg0 == D_8419120C) {
        Port_XcheckVisualActorDone(arg0 == D_84191208 ? 1 : 2);
    }
    arg0->unk_7E8 = 0;
    func_8411FEE8(0);
    func_841206D0(arg0);
}

extern void func_841089D8(s32);
void func_84111C1C(void) {
    func_841089D8(1);
}
void func_84111C1C_padding(void) {}

extern s32 func_800238C4(void);
void func_84111C44(void) {
    (void)func_841089D8(1);
    (void)func_800238C4();
}

void func_84111C6C(void) {
    func_841089D8(0);
}

extern s32 func_8411DC80(u16, s32 *, s32);

s32 func_84111C8C(ActivePokemon *arg0) {
    u8 *result;
    u8 *v0;

    if (Port_ModHasModel(arg0->displayObject.modelId)) return 1; // PORT: a mod's model has no event tracks
    v0 = arg0->displayObject.unk_000.unk_0C;
    result = (u8 *)Port_ModelAnimationBank(v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if ((*(u8 *)(result + 5) - 1 < 0) || (func_8411DC80(arg0->displayObject.modelId, (s32 *)D_84183A28, 0x12) != 0)) { // PORT: the bank's eventCount (+5 on both)
        return 1;
    }
    return 0;
}

extern s32 func_8411DC80(u16, s32 *, s32);

s32 func_84111CF8(ActivePokemon *arg0) {
    u8 *result;
    u8 *v0;

    if (Port_ModHasModel(arg0->displayObject.modelId)) return 1; // PORT: a mod's model has no event tracks
    v0 = arg0->displayObject.unk_000.unk_0C;
    result = (u8 *)Port_ModelAnimationBank(v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if ((*(u8 *)(result + 5) - 1 < 0) || (func_8411DC80(arg0->displayObject.modelId, (s32 *)D_84183A3C, 0x12) != 0)) { // PORT: the bank's eventCount (+5 on both)
        return 1;
    }
    return 0;
}

void func_84111D64(ActivePokemon *arg0, s32 arg1) {
    // PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
    // PORT: a doll in place of a missing model is the actor's own, not Substitute's shared one
    if (arg0->unk_658 == 0xFC && arg0->displayObject.unk_000.unk_0C == PokeIcon_GetLoadedGeometry(D_84190518)) {
        ModelAnim_SetResourceAnimation(D_84190518, arg0, arg1);
    } else {
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, arg0, arg1);
    }
}

extern void func_80024974(s32, s16, s16, s32, s32);
void func_84111DB4(ActivePokemon *arg0, s32 arg1) {
    if ((arg0->displayObject.unk_024.y) == 0.0f) {
        func_80024974(func_8411E1F8(arg0) & 0xFF, (arg0->displayObject.modelId), (arg0->displayObject.unk_040.unk_00), 0, arg1);
    } else {
        func_80024974(func_8411E1F8(arg0) & 0xFF, (arg0->displayObject.modelId), (arg0->displayObject.unk_040.unk_00), 1, arg1);
    }
    ModelAnim_SetFrame(arg0, (s16) arg1);
}

// PORT: ModelAnim_SetEventTrack is declared in port_types.h
// PORT: the matching K&R form hides arg1, which the callers pass in a1 and ModelAnim_SetEventTrack reads from it
void func_84111E50(ActivePokemon *arg0, s32 arg1) {
    if ((arg0->displayObject.unk_054.unk_02 & 1) == 0) {
        ModelAnim_SetEventTrack(arg0, arg1);
    }
}

extern void ModelAnim_SetEventFrame(void *, s16);
s32 func_84111CF8();

void func_84111E80(ActivePokemon *arg0, s32 arg1) {
    if (!((arg0->displayObject.unk_054.unk_02) & 1) && (func_84111CF8(arg0) == 0)) {
        ModelAnim_SetEventFrame(arg0, arg1);
    }
}

extern u8 *D_84193DD0;
extern s32 func_84111C8C(ActivePokemon *);
extern s32 func_84111CF8(ActivePokemon *);
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern s32 ModelAnim_IsEventTrackDone();
void BattleAnim_ClearFinishedEventTrack(ActivePokemon *arg0) {
    u16 flags;
    if ((arg0->displayObject.unk_054.unk_02 & 1) != 0) return;
    if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] == 32) return;
    if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) return;
    if (func_84111C8C(arg0) != 0) return;
    if (func_84111CF8(arg0) != 0) return;
    flags = arg0->unk_7F4;
    if ((flags & 2) == 0 && (flags & 1) == 0 &&
        arg0->displayObject.unk_054.unk_04 != 0 && ModelAnim_IsEventTrackDone(arg0) != 0) {
        ModelAnim_SetEventTrack(arg0, -1);
    }
}

s32 ModelAnim_IsEventTrackDone();
s32 func_84111FA4(ActivePokemon *arg0) {
    if ((arg0->displayObject.unk_054.unk_04) == 0) {
        return 1;
    }
    if (ModelAnim_IsEventTrackDone(arg0) != 0) { // PORT: retail passes its a0 through (was called with no argument)
        return 1;
    }
    return 0;
}

extern void func_8003EF60(u8 *arg0); // PORT: as defined in src/3EA20.c
// PORT: retail passes its a0 (the actor) straight through to func_8003EF60, which sets bit 0 of the event-channel
// flags. Declared (void) and called with no argument, the host set that bit at whatever address was left in rdi.
void func_84111FEC(ActivePokemon *arg0) {
    func_8003EF60((u8 *)arg0);
}

extern void func_84111D64(ActivePokemon *, s32);
void func_8411200C(ActivePokemon *arg0) {
    s16 temp = arg0->displayObject.modelId;
    if (temp == 0x64) {
        func_84111D64(arg0, 7);
    } else if (temp == 0x6E) {
        func_84111D64(arg0, 7);
    } else if (temp == 0xA9) {
        func_84111D64(arg0, 7);
    } else {
        func_84111D64(arg0, *(u8 *)((u8 *)arg0->animationRecords + 0x13D8));
    }
    func_84111DB4(arg0, 0);
}

void func_841120A4(ActivePokemon *arg0) {}

extern void func_84111D64(ActivePokemon *, s32);
void func_841120AC(ActivePokemon *arg0, s32 arg1, s32 arg2) {
    s32 temp_v0;
    temp_v0 = arg1 * 0x14;
    func_84111D64(arg0, *(u8 *)(arg0->animationRecords + temp_v0));
    func_84111E50(arg0, *(s8 *)(arg0->animationRecords + temp_v0 + 1));
    func_84111DB4(arg0, (Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04) * // PORT: end frames (raw BE curve data)
        ((arg2 / Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04)) + 1)) - arg2);
}

extern void func_84111D64(ActivePokemon *, s32);
void func_84112158(ActivePokemon *arg0, s32 arg1) { func_84111D64(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14)); func_84111E50(arg0, *(s8 *)((u8 *)arg0->animationRecords + arg1 * 0x14 + 1)); func_84111DB4(arg0, 0); func_84111E80(arg0, 0); }

void BattleAnim_SetAnimationAndFrame(ActivePokemon *arg0, s32 animation, s32 event, s32 frame) {
    func_84111D64(arg0, animation);
    func_84111E50(arg0, event);
    func_84111DB4(arg0, frame);
    func_84111E80(arg0, frame);
}

/* mkdraft:func_84112218 begin */
void func_84112218(ActivePokemon *arg0, s32 arg1, s32 arg2) {
    func_84111D64(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14));
    func_84111E50(arg0, *(u8 *)((u8 *)arg0->animationRecords + arg1 * 0x14 + 1));
    func_84111DB4(arg0, arg2);
    func_84111E80(arg0, arg2);
}
/* mkdraft:func_84112218 end */

void func_84112290(ActivePokemon *arg0) {
    func_8003EF70(arg0);
    arg0->displayObject.unk_000.unk_02 = arg0->displayObject.unk_000.unk_02 | 0x20;
    ModelAnim_SetEventTrack(arg0, -1);
    ModelAnim_SetEventFrame(arg0, 0);
}

extern s32 func_84111C8C(ActivePokemon *);
extern void func_84112158(ActivePokemon *, s32);
void func_841122D4(ActivePokemon *arg0) { if (func_84111C8C(arg0) != 0) { func_84112158(arg0, 0x105); } else { arg0->unk_7F4 |= 1; func_84111E50(arg0, *(u8 *)(arg0->animationRecords + 0x1465)); } }

/* mkdraft:func_84112324 begin */
void func_84112324(ActivePokemon *arg0) {
    if (func_84111C8C(arg0) != 0) {
        func_84111D64(arg0, *(u8 *)(arg0->animationRecords + 0x1464));
        if (arg0->displayObject.modelId == 0x6E) {
            func_84111E50(arg0, *(s8 *)(arg0->animationRecords + 0x1465));
            if (*(s8 *)(arg0->animationRecords + 0x1465) >= 0) {
                func_84111E80(arg0, arg0->displayObject.unk_054.unk_04->unk_0A - 1);
            }
        }
        if (ModelAnim_IsFinished(arg0) != 0) {
            func_84111DB4(arg0, 0);
        }
    } else {
        arg0->unk_7F4 |= 1;
        func_84111D64(arg0, *(u8 *)(arg0->animationRecords + 0x1464));
        func_84111E50(arg0, *(s8 *)(arg0->animationRecords + 0x1465));
        if (*(s8 *)(arg0->animationRecords + 0x1465) >= 0) {
            func_84111E80(arg0, arg0->displayObject.unk_054.unk_04->unk_0A - 1);
        }
    }
}
/* mkdraft:func_84112324 end */

s32 func_84112418(ActivePokemon *arg0) { if (func_84111C8C(arg0)) { if (ModelAnim_IsFinished(arg0) != 0) { func_84111DB4(arg0, 0); } return 0; } return 0; }

extern void func_84111D64(ActivePokemon *, s32);
extern s32 func_8411DC80(u16, s32 *, s32);

void func_84112464(ActivePokemon *arg0) {
        if (arg0->displayObject.modelId == 0xFC) {
        func_84111D64(arg0, arg0->animationRecords[0x139C]);
        func_84111DB4(arg0, 0);
        arg0->displayObject.unk_000.unk_02 &= 0xFFDF;
        func_84111FEC(arg0);
        arg0->unk_7F4 |= 2;
        return;
    }
    func_84111D64(arg0, arg0->animationRecords[0x13D8]);
    func_84111E50(arg0, arg0->animationRecords[0x13D9]);
    if (func_8411DC80(arg0->displayObject.modelId, D_84183A50, 10) != 0) {
        func_84111DB4(arg0, 0);
        func_84111E80(arg0, 0);
    } else {
        func_84111DB4(arg0, 6);
        func_84111E80(arg0, 6);
    }
    arg0->displayObject.unk_000.unk_02 &= 0xFFDF;
    func_84111FEC(arg0);
    arg0->unk_7F4 |= 2;
}


void func_84112564(ActivePokemon *arg0) {
    D_84193DD0[1] |= 1;
}

void func_84112580(ActivePokemon *arg0) {
    D_84193DD0[1] |= 4;
}

void func_8411259C(void) {
}

void func_841125A4(ActivePokemon *arg0) {
    s32 i;

    for (i = 0; i < 7; i++) {
        arg0->callbacks[i] = D_84183D50;
    }
}

// Sets an actor's seven presentation callbacks to set arg1 of D_84183D54. Set 2 is "<user> used <move>!" on the user's
// actor (the move's animation follows: set 4 attacks, BattleAnim_BeginMoveAnimation; set 9 stat changes, ...).
void func_841125F4(ActivePokemon *arg0, s32 arg1) {
    ActivePokemonCallbackSet *temp_v0;

    if (arg1 == 2) { // PORT: battle cross-check: a move's presentation starts (src/port/xcheck.c)
        Port_XcheckMoveStart(arg0 == D_84191208);
    }
    // PORT: summary cards: the move is revealed when it is presented: set 2, and the sets of the two-turn moves' charge
    // turns (6 Fly, 7 Dig, 8 the others: SolarBeam, Skull Bash, Sky Attack...) and of Dig's strike from underground
    // (15), which does not go through set 2 (seen in Free Battle runs with each move), and TRANSFORM's (13), whose card
    // then turns into the target. Moves with yet other sets (SUBSTITUTE 11, CURSE, BIDE, BEAT UP) are revealed when
    // their "used" message comes up (func_841358B0).
    if (arg1 == 2 || arg1 == 6 || arg1 == 7 || arg1 == 8 || arg1 == 13 || arg1 == 15) {
        Port_EnhMovePresented(arg0 == D_84191208 ? 0 : 1, D_84193DD0 ? D_84193DD0[8] : 0);
    }

    temp_v0 = &D_84183D54[arg1];
    arg0->callbacks[0] = temp_v0->steps[0];
    arg0->callbacks[1] = temp_v0->steps[1];
    arg0->callbacks[2] = temp_v0->steps[2];
    arg0->callbacks[3] = temp_v0->steps[3];
    arg0->callbacks[4] = temp_v0->steps[4];
    arg0->callbacks[5] = temp_v0->steps[5];
    arg0->callbacks[6] = temp_v0->steps[6];
}

void BattleAnim_RunObjectCallbacks(ActivePokemon *arg0) {
    for (D_841911F4 = 0; D_841911F4 < 7; D_841911F4++) {
        arg0->callbacks[D_841911F4](arg0);
    }
    (arg0->unk_7E8)++;
}

extern ActivePokemon *func_8411E164();
extern void func_841125A4(ActivePokemon *);
extern void func_84112158(ActivePokemon *, s32);
void func_841126C8(ActivePokemon *arg0) {
    func_841125A4(func_8411E164(arg0));
    func_84112158(func_8411E164(arg0), 0xFB);
}

void func_84112704(ActivePokemon *arg0) {
    void *temp_v0;

    temp_v0 = (arg0->unk_664);
    (arg0->unk_644) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x20)));
    (arg0->unk_640) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x1C)));
    (arg0->unk_654) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0xC)));
    (arg0->unk_64C) = (f32) (*(f32 *)((u8 *)(temp_v0) + (4)));
    (arg0->unk_650) = (f32) (*(f32 *)((u8 *)(temp_v0) + (8)));
    (arg0->unk_654) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0xC)));
    (arg0->unk_634) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x10)));
    (arg0->unk_638) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x14)));
    (arg0->unk_63C) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x18)));
    (arg0->unk_648) = (f32) (*(f32 *)((u8 *)(temp_v0) + (0x14)));
}

extern void func_80003F74(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadModelResource(ActivePokemon *arg0) {
    u8 *start;
    u8 *end;
    s32 *entry;
    entry = ((s32 (*)[4])D_841910DC)[Port_ModBasis(arg0->unk_658)]; // PORT: a mod's Pokémon has its basis's records
    start = (u8 *)(entry[0] + *(s32 *)(D_841910DC + 4));
    end = start + entry[1];
    func_80003F74(D_84191210 + func_8411E1F8(arg0) * 5600, start, end, 0);
    arg0->animationRecords = D_84191210 + func_8411E1F8(arg0) * 5600;
    Port_ModRecords(arg0->unk_658, arg0->animationRecords); // PORT: with its own clips and timing (src/port/mods.h)
}

void func_8411281C(ActivePokemon *arg0) {
    BattleAnim_LoadModelResource(arg0);
}

/* mkdraft:func_8411283C begin */
// PORT: func_8003F018 is declared in port_types.h
// PORT: func_8003F1DC is declared in port_types.h
extern void func_8003F114(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern u8 *D_84193DD0;

void func_8411283C(ActivePokemon *arg0) {
    s32 index;
    s32 i;
    u8 *elem;

    for (i = 0; i < 2; i++) {
        elem = (u8 *)&arg0->afterimages[i].displayObject;
        func_8003F018(elem);
        func_8003F1DC(elem);
        func_8003F114(elem, 0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
        index = func_8411E1F8(arg0);
        SceneObject_SetModelVariant(arg0, arg0->displayObject.modelId, *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14));
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, elem, 0); // PORT: elem was cast to s32
        *(u8 *)(elem + 2) &= ~0x40;
        *(u8 *)(elem + 1) &= ~1;
    }
}
/* mkdraft:func_8411283C end */

// PORT: func_8003F018 is declared in port_types.h
// PORT: ModelAnim_SetEventTrack is declared in port_types.h
extern void func_8003F114(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: func_8003F1DC is declared in port_types.h
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
extern u8 * D_84193DD0;
void func_8411293C(ActivePokemon *arg0, S1_unk_D_86002F58_004_000 *arg1, s16 arg2) {
    s32 index;
    func_8003F018((u8 *)arg1);
    func_8003F1DC((u8 *)arg1);
    func_8003F114((u8 *)arg1, arg2, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    index = func_8411E1F8(arg0);
    SceneObject_SetModelVariant((u8 *)arg1, arg1->modelId, *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14));
    ModelAnim_SetResourceAnimation(arg0->unk_5C0, (u8 *)arg1, *(u8 *)(arg0->animationRecords + 0x139C));
    ModelAnim_SetEventTrack((u8 *)arg1, *(u8 *)(arg0->animationRecords + 0x139D));
}

void func_841129E8(ActivePokemon *arg0, s16 arg1, void *arg2) { // PORT: arg2 is the geometry pointer (was s32)
    extern void func_8003F114(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
    extern void SceneObject_SetModelVariant(u8 *, s32, u16);
    s32 index;

    func_8003F114(arg0, 0, arg1, arg2);
    index = func_8411E1F8(arg0);
    SceneObject_SetModelVariant(arg0, arg1,
        *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14));
}

/* mkdraft:func_84112A40 begin */
// PORT: func_8003F1DC is declared in port_types.h
extern void func_8003F114(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void SceneObject_SetModelVariant(u8 *, s32, u16);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
extern u8 *D_84193DD0;

void func_84112A40(ActivePokemon *arg0) {
    s32 index;
    s32 i;
    u8 *elem;

    for (i = 0; i < 2; i++) {
        elem = (u8 *)&arg0->afterimages[i].displayObject;
        func_8003F1DC(elem);
        func_8003F114(elem, 0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
        index = func_8411E1F8(arg0);
        SceneObject_SetModelVariant(elem, arg0->displayObject.modelId, *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x14));
        ModelAnim_SetFrame(elem, 0);
        ModelAnim_SetResourceAnimation(arg0->unk_5C0, elem, 0); // PORT: elem was cast to s32
        *(u8 *)(elem + 2) &= ~0x40;
        *(u8 *)(elem + 1) &= ~1;
    }
}
/* mkdraft:func_84112A40 end */

void func_84112B44(ActivePokemon *arg0) {
    BattleAnim_LoadModelResource(arg0);
}

// PORT: func_8003F1DC is declared in port_types.h
extern void func_84108E00(ActivePokemon *, s32);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern u8 * D_84193DD0;
void BattleAnim_LoadSpecialModel(ActivePokemon *arg0) {
    if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) != 0) {
        if (arg0->unk_658 == 50 || arg0->unk_658 == 51) {
            return;
        }
    }
    if (arg0->unk_658 != 252) {
        arg0->unk_658 = 252;
        func_84112B44(arg0);
        func_84113014(arg0);
        func_8003F1DC(arg0);
        func_841129E8(arg0, 252, PokeIcon_GetLoadedGeometry(D_84190518)); // PORT: read loadedModel->geometry[0] at N64 offsets
        func_84112158(arg0, 251);
        func_84112704(arg0);
        func_841242C0();
        if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] == 0x20) {
            func_84108E00(arg0, 1);
        }
        if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) {
            func_84108E00(arg0, 2);
        }
        arg0->unk_7EA = 0;
    }
}

extern void func_84108F88(ActivePokemon *, s32);
// PORT: func_8003F1DC is declared in port_types.h
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 * D_84193DD0;
void BattleAnim_RefreshSpeciesModel(ActivePokemon *arg0) {
    if (arg0->unk_65C == arg0->unk_658) return;
    arg0->unk_658 = arg0->unk_65C;
    func_84112B44(arg0);
    func_84113014(arg0);
    func_8003F1DC(arg0);
    func_841129E8(arg0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    if (arg0->unk_658 == 50 || arg0->unk_658 == 51) arg0->displayObject.unk_000.unk_02 &= ~0x40;
    func_84112158(arg0, 251);
    func_84112704(arg0);
    func_841242C0();
    func_8411EFE4(arg0);
    if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] == 32) func_84108F88(arg0, 1);
    if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) func_84108F88(arg0, 2);
    arg0->unk_7EA = 0;
    arg0->unk_7F4 = 0;
}

extern void BattleAnim_RefreshSpeciesModel();
void func_84112DB8(void) {
    if ((*(u16 *)((u8 *)(D_84193DD0) + (0x12))) & 1) {
        BattleAnim_LoadSpecialModel(D_84191208);
    } else {
        BattleAnim_RefreshSpeciesModel(D_84191208);
    }
    if ((*(u16 *)((u8 *)(D_84193DD0) + (0x22))) & 1) {
        BattleAnim_LoadSpecialModel(D_8419120C);
        return;
    }
    BattleAnim_RefreshSpeciesModel(D_8419120C);
}

extern void BattleAnim_RefreshSpeciesModel();
void func_84112E40(ActivePokemon *arg0) {
// PORT: func_8411F750 is declared by the port (merge)
    s32 index;

    index = func_8411E1F8(func_8411F750(*(u8 *)D_84193DD0)); // PORT: the actor went through the s32 local
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 1) != 0) {
        BattleAnim_LoadSpecialModel(arg0);
        return;
    }
    BattleAnim_RefreshSpeciesModel(arg0);
}


void func_84112EAC(ActivePokemon *arg0) {
    if ((arg0->displayObject.modelId) == 0xFC) {
        BattleAnim_RefreshSpeciesModel(arg0);
    }
}

// PORT: func_8003F1DC is declared in port_types.h
extern void func_8411F558(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void func_84112EDC(ActivePokemon *arg0) {
    arg0->unk_658 = arg0->unk_65C;
    func_84112B44(arg0);
    func_84113014(arg0);
    func_8003F1DC(arg0);
    func_841129E8(arg0, arg0->unk_658, PokeIcon_GetLoadedGeometry(arg0->unk_5C0));
    if (arg0->unk_658 == 0x32 || arg0->unk_658 == 0x33) {
        arg0->displayObject.unk_000.unk_02 &= 0xFFBF;
    }
    func_84112158(arg0, 0xFB);
    func_84112704(arg0);
    func_841242C0();
    func_8411EFE4(arg0);
    if (D_84191208 == arg0) {
        func_8411F558(D_84193F88->camera, arg0);
    } else {
        func_8411F558(D_84193F8C->camera, arg0);
    }
    func_84112A40(arg0);
    arg0->unk_7EA = 0;
    arg0->unk_7F4 = 0;
}

// PORT: func_80041FD0 is declared in port_types.h
void func_84112FD0(u8 *arg0, u16 arg1, Func80041FA0State arg2, s32 arg3) {
    func_80041FD0(arg0, arg1, arg2, arg3);
}

void func_84112FFC(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_678 = arg1;
}

void func_84113004(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_664 = arg1;
}

void func_8411300C(ActivePokemon *arg0, u8 *arg1) { // PORT: arg1 is a pointer (was s32)
    arg0->unk_668 = arg1;
}

// Zero-valued absolute symbol in linker_scripts/us/pokegs.ld; the base built from
// it assembles to `lui $t8, 0; addiu $t8, $t8, 0`.
extern u8 _gp;
extern u8 D_49B780[];
extern void func_80003F74(u8 *, u8 *, u8 *, s32);
extern void func_84112FFC(ActivePokemon *, u8 *);
extern void func_84113004(ActivePokemon *, u8 *);
extern void func_8411300C(ActivePokemon *, u8 *);


// PORT: the per-species battle records func_84113014 copies from ROM stay big-endian; these swap the fields the
// battle reads (the others are left as stored).
static void Port_SwapSpeciesOffsets(u8 *p) { // 0x20 (unk_678): f32 x, y, z, 0xC; s16 0x10, 0x12
    Port_SwapWords(p, 4);
    Port_SwapHalves(p + 0x10, 2);
}
static void Port_SwapSpeciesScales(u8 *p) { // 0x30 (unk_664): f32 words
    Port_SwapWords(p, 12);
}
static void Port_SwapSpeciesE98(u8 *p) { // 0x20 (unk_668): s16 0, 2; f32 4, 8, 0xC; s16 0x10, 0x12
    Port_SwapHalves(p, 2);
    Port_SwapWords(p + 4, 3);
    Port_SwapHalves(p + 0x10, 2);
}

void func_84113014(ActivePokemon *arg0) {
    u8 *p1;
    u8 *e1;
    u8 *p2;
    u8 *e2;
    u8 *p3;
    u8 *e3;
    u8 *p4;
    // FAKE: e1..e4 are never read. IDO still reserves four bytes of frame for each
    // declared-but-dead pointer local, which widens the frame from 0x38 to the ROM's
    // 0x48; drop them and the frame and every spill slot shrink.
    u8 *e4;
    s32 basis = Port_ModBasis(arg0->unk_658); // PORT: a mod's Pokémon has its basis's (src/port/mods.h)

    // p1..p4 are D_49B780 plus a 24-bit table offset: the ROM adds the data-section
    // base (D_22E0, D_5730, _gp, D_8970) to the row offset, then keeps the low 24
    // bits. Spelled as a subtraction of the negated offset because IDO preserves a
    // subtraction's source order when it folds the negation away, which puts the
    // base in the first addu source operand as the ROM does; `base + masked` emits
    // the operands swapped.
    p1 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((basis * 0x30 - 0x30) + &D_22E0)) & 0xFFFFFF)));
    p2 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((basis * 0x20 - 0x20) + &D_5730)) & 0xFFFFFF)));
    p3 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((basis * 0x20 - 0x20) + &_gp)) & 0xFFFFFF)));
    p4 = (u8 *)((s32)&D_49B780 - (0 - (((s32)((basis * 0x50 - 0x50) + &D_8970)) & 0xFFFFFF)));
    if (arg0 == D_84191208) {
        func_80003F74(D_84193ED8 + func_8411E1F8(arg0) * 0x50, p4, p4 + 0x50, 0);
        func_80003F74(D_84193DF8 + func_8411E1F8(arg0) * 0x20, p3, p3 + 0x20, 0); Port_SwapSpeciesOffsets(D_84193DF8 + func_8411E1F8(arg0) * 0x20); // PORT
        func_80003F74(D_84193E38 + func_8411E1F8(arg0) * 0x30, p1, p1 + 0x30, 0); Port_SwapSpeciesScales(D_84193E38 + func_8411E1F8(arg0) * 0x30); // PORT
        if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: or a doll in place of a missing model
            func_80003F74(D_84193E98 + func_8411E1F8(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(D_84193E98 + func_8411E1F8(arg0) * 0x20); // PORT
        }
    } else {
        func_80003F74(D_84193ED8 + func_8411E1F8(arg0) * 0x50, p4, p4 + 0x50, 0);
        func_80003F74(D_84193DF8 + func_8411E1F8(arg0) * 0x20, p3, p3 + 0x20, 0); Port_SwapSpeciesOffsets(D_84193DF8 + func_8411E1F8(arg0) * 0x20); // PORT
        func_80003F74(D_84193E38 + func_8411E1F8(arg0) * 0x30, p1, p1 + 0x30, 0); Port_SwapSpeciesScales(D_84193E38 + func_8411E1F8(arg0) * 0x30); // PORT
        if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: as above
            func_80003F74(D_84193E98 + func_8411E1F8(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(D_84193E98 + func_8411E1F8(arg0) * 0x20); // PORT
            *(f32 *)(D_84193E98 + func_8411E1F8(arg0) * 0x20 + 8) *= -1.0f;
            *(s16 *)(D_84193E98 + func_8411E1F8(arg0) * 0x20 + 2) *= -1;
            if (*(s16 *)(D_84193E98 + func_8411E1F8(arg0) * 0x20 + 0x12) /* PORT: D_84193EAA is an N64 alias */ != 0x200) {
                p2 = (u8 *)((((s32)((*(s16 *)(D_84193E98 + func_8411E1F8(arg0) * 0x20 + 0x12) /* PORT: D_84193EAA is an N64 alias */ * 0x20 - 0x40) + &D_5730)) & 0xFFFFFF) + (s32)&D_49B780);
                func_80003F74(D_84193E98 + func_8411E1F8(arg0) * 0x20, p2, p2 + 0x20, 0); Port_SwapSpeciesE98(D_84193E98 + func_8411E1F8(arg0) * 0x20); // PORT
            }
        }
    }
    // PORT: the cameras aim at the middle of a mod's model, not of its basis's (src/port/mods.h)
    Port_ModView(arg0->unk_658, (f32 *)(D_84193E38 + func_8411E1F8(arg0) * 0x30), (f32 *)(D_84193DF8 + func_8411E1F8(arg0) * 0x20));
    arg0->unk_67C = D_84193ED8 + func_8411E1F8(arg0) * 0x50; // PORT: the pointers here were s32
    func_84112FFC(arg0, D_84193DF8 + func_8411E1F8(arg0) * 0x20);
    func_84113004(arg0, D_84193E38 + func_8411E1F8(arg0) * 0x30);
    if (arg0->unk_658 != 0xFC || arg0->unk_65C == 0xFC) { // PORT: as above
        func_8411300C(arg0, D_84193E98 + func_8411E1F8(arg0) * 0x20);
    }
}

s32 func_841133EC(ActivePokemon *arg0) {
    return D_84193DD8.flags & 0xD0; // PORT: was D_84193DDC
}

extern s32 func_8003F904(SceneBackgroundRequest *);
s32 func_84113400(ActivePokemon *arg0) {
    func_8003F904(&D_84193DD8);
    return D_84193DD8.flags & 0xC0; // PORT: was D_84193DDC
}

extern void func_8410373C(SceneBackgroundRequest *);

s32 func_84113430(ActivePokemon *arg0) {
    extern void Port_XcheckEffectLoad(int);
    s32 pending = func_84113400(arg0);
    Port_XcheckEffectLoad(pending == 0);
    if (pending == 0) {
        func_8410373C(&D_84193DD8);
        return 1;
    }
    return 0;
}

extern void func_84103640(SceneBackgroundRequest *, s16);
void func_8411346C(s32 arg0) {
    func_8411FEE8(0xFFFF);
    func_84103640(&D_84193DD8, 0);
}

extern void func_84103694(SceneBackgroundRequest *, s16);
void func_841134A0(ActivePokemon *arg0) {
    func_8411FEE8(0xFFFF);
    func_84103694(&D_84193DD8, arg0->unk_618);
}

extern u8 func_80062D20(u8);
void func_841134D8(ActivePokemon *arg0) {
    func_8411FEE8(0xFFFF);
    if (arg0->unk_618 != 0xF8) {
        if (func_80062D20(D_84193DD0[8]) != 0x4D &&
            func_80062D20(D_84193DD0[8]) != 0x1D) {
            return;
        }
    }
    func_84111C44();
    func_84103694(&D_84193DD8, arg0->unk_618);
}

void func_84113560(s32 arg0) {
    func_84103694(&D_84193DD8, (s16)arg0);
}

extern u8 D_84190520[];
extern u8 D_49B780[];
extern void func_80003F74(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadCameraTrackResource(u8 arg0) {
    u8 *rom;
    if (D_841910D8 == 20 && arg0 == 0) arg0 = 1;
    if (D_841910D8 == 25 && arg0 == 3) arg0 = 1;
    { // PORT: an arena mod can rule out some of the six tracks too: the next one that it does not
        s32 tries;
        for (tries = 0; tries < 6 && Port_ArenaSkipsIntro(arg0); tries++) arg0 = (arg0 + 1) % 6;
    }
    D_841911F9 = arg0;
    rom = D_49B780 + (D_84183A90[D_841911F9] & 0xFFFFFF);
    func_80003F74(D_84190520, rom, rom + D_841851BC[D_841911F9][12], 0); // PORT: was D_841851D4[n][0], the same halfword
    // PORT: the track is six channels of s16 keyframes (func_8410BDA0), big-endian in ROM: swap them to host order.
    Port_SwapHalves(D_84190520, (u16)D_841851BC[D_841911F9][12] / 2);
}

extern u8 D_49B780[];
extern u8 D_8418455C[];
extern void func_80003F74(u8 *, u8 *, u8 *, s32);
void BattleAnim_LoadSpeciesCameraPreset(ActivePokemon *arg0) {
    u8 *rom;
    unk_func_84113658 *destination;
    unk_func_84113658 record;
    rom = D_49B780 + (((u32)D_E0A0 + (arg0->displayObject.modelId - 1) * 16) & 0xFFFFFF);
    func_80003F74((u8 *)&record, rom, rom + 16, 0);
    destination = (unk_func_84113658 *)(D_8418455C + 1092);
    destination->unk_00 = record.unk_00;
    destination->unk_02 = record.unk_02;
    destination->unk_04 = record.unk_04;
    destination->unk_08 = record.unk_08;
    destination->unk_0A = record.unk_0A;
    destination->unk_0C = record.unk_0C;
}

extern u8 * D_84193DD0;
void func_841136E8(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7F4 & 0x10) != 0) {
        index = func_8411E1F8(arg0);
        if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) == 0) { arg0->unk_7F4 &= 0xFFEF; func_84108AF8(arg0); }
    }
    if ((arg0->unk_7F4 & 0x20) != 0) {
        index = func_8411E1F8(arg0);
        if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) != 0x20) { arg0->unk_7F4 &= 0xFFDF; func_84108AF8(arg0); }
    }
    if ((arg0->unk_7F4 & 0x40) != 0) {
        index = func_8411E1F8(arg0);
        if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) & 7) == 0) { arg0->unk_7F4 &= 0xFFBF; func_84108AF8(arg0); }
    }
}

void func_841137F0(ActivePokemon *arg0) {}

extern void func_84111D64(ActivePokemon *, s32);
void func_841137F8(ActivePokemon *arg0) { if ((arg0->unk_7E8 % 0xC8) == 0) { func_84111E50(arg0, (arg0->animationRecords)[0x139D]); func_84111E80(arg0, 0); } if (ModelAnim_IsFinished(arg0) != 0) { if (arg0->displayObject.unk_040.unk_00 != (arg0->animationRecords)[0x139C]) { func_84111D64(arg0, (arg0->animationRecords)[0x139C]); } else { func_84111DB4(arg0, 0); } } }

extern void func_84111D64(ActivePokemon *, s32);
void func_8411388C(ActivePokemon *arg0) { if ((arg0->unk_7E8 % 0xC8) == 0) { func_84111E50(arg0, (arg0->animationRecords)[0x1479]); func_84111E80(arg0, 0); } if (ModelAnim_IsFinished(arg0) != 0 || arg0->displayObject.unk_040.unk_00 != (arg0->animationRecords)[0x1478]) { func_84111D64(arg0, (arg0->animationRecords)[0x1478]); func_84111DB4(arg0, 0); } }

extern void func_84112218(ActivePokemon *, s32, s32);
void func_84113920(ActivePokemon *arg0) {
    s32 index;

    index = func_8411E1F8(arg0);
    if (((*(u16 *)((u8 *)(D_84193DD0) + (index << 4) + 0x12)) & 4) != 0) {
        if (arg0->displayObject.modelId == 0x32) {
            func_84112218(arg0, 0x102, 0x28);
            return;
        }
    }
    index = func_8411E1F8(arg0);
    if (((*(u16 *)((u8 *)(D_84193DD0) + (index << 4) + 0x12)) & 4) != 0) {
        if (arg0->displayObject.modelId == 0x33) {
            func_84112218(arg0, 0x102, 0x30);
        }
    }
}

extern void func_84112218(ActivePokemon *, s32, s32);
extern void func_8411EE74();
extern u8 * D_84193DD0;
s32 func_841139D0(ActivePokemon *arg0) {
    s32 result;
    s32 index;
    result = 0;
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 2) != 0) { func_8411388C(arg0); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId != 0x32 && arg0->displayObject.modelId != 0x33) { func_8411EE74(arg0); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId == 0x32) { func_84112218(arg0, 0x102, 0x28); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) != 0 && arg0->displayObject.modelId == 0x33) { func_84112218(arg0, 0x102, 0x30); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) == 0x20) { func_84112464(arg0); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) & 7) != 0) { func_84112324(arg0); result = 1; goto done; }
    index = func_8411E1F8(arg0);
    if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x0E) == 0) { func_8411EE74(arg0); result = 1; }
done: return result;
}

void BattleAnim_Dispatch_001(ActivePokemon *arg0) {
    if ((func_841139D0(arg0) == 0) && ((arg0->displayObject.unk_040.unk_00) != 0)) {
        func_84112158(arg0, 0xFB);
    }
    func_841136E8(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84112158(ActivePokemon *, s32);
void BattleAnim_Dispatch_190(ActivePokemon *arg0) {
    s32 index;

    if ((func_841139D0(arg0) == 0) && (arg0->displayObject.unk_040.unk_00 != 0)) {
        func_84112158(arg0, 0xFB);
    }
    func_841136E8(arg0);
    index = func_8411E1F8(arg0);
    if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 8) != 0) {
        Vec3f_SetComponentsDuplicate((f32 *)&arg0->displayObject.unk_030.x,
            0.8000000119f, 0.8000000119f, 0.8000000119f);
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}

void BattleAnim_Dispatch_002(ActivePokemon *arg0) {
    if (func_841139D0(arg0) == 0) {
        func_841137F8(arg0);
    }
}

void func_84113D38(ActivePokemon *arg0) {
    if ((func_841139D0(arg0) == 0) && ((arg0->displayObject.unk_040.unk_00) != 0)) {
        func_84112158(arg0, 0xFB);
    }
    func_841136E8(arg0);
}

extern void func_84113560(s32);
extern u8 D_841911FA;
extern u8 * D_84193DD0;
void BattleAnim_Dispatch_218(ActivePokemon *arg0) {
    s32 index;
    if (D_841911FA == 0) { func_84111C1C(); }
    if (D_841911FA == 0) {
        index = func_8411E1F8(arg0);
        if (((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12)) & 0x10) != 0) { func_84113560(0x11C); }
        else { index = func_8411E1F8(arg0); if (((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12)) & 0x20) != 0) { func_84113560(0x11E); } else { index = func_8411E1F8(arg0); if (((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12)) & 0x40) != 0) func_84113560(0x11D); } }
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_LoadSpeciesCameraPreset(ActivePokemon *);
// PORT: func_8411F750 is declared by the port (merge)
extern void func_8002B43C(void);
extern u32 func_8003570C(void);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_841125F4(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern u8 D_841911FA;
extern u8 * D_84193DD0;
void BattleAnim_ConfigureGuardedCategoryCamera(ActivePokemon *arg0) {
    u8 blocked = 0;
    if (func_84113430(arg0) == 0) return;
    if (D_841911FA == 0) {
        if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 16) != 0) func_8410890C(284, arg0);
        else if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 32) != 0) func_8410890C(286, arg0);
        else if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 64) != 0) func_8410890C(285, arg0);
    }
    D_841911FA = 1;
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 104:
        func_8002B43C();
        func_8411FEE8(150);
        func_84111348(arg0, 4);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        break;
    case 105:
        func_8411FEE8(150);
        func_8002B2FC();
        func_84111348(arg0, 4);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        break;
    case 92:
        func_8411FEE8(300);
        func_84111348(arg0, 4);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        break;
    case 93:
        func_8411FEE8(300);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        func_84111348(arg0, 8);
        break;
    case 94:
        func_8411FEE8(300);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        func_84111348(arg0, 9);
        break;
    case 95:
        if (func_8411F82C(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F7E0(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F8C4(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            func_8411FEE8(45);
            D_841911E0->unk_98 = D_84183C44[func_8003570C() % 7U];
            if (D_841911E0->unk_98 == 5) {
                func_841125F4((void *)func_8411E164(arg0), 0);
                func_84111348(arg0, 12);
                if (func_8411F82C(func_8411E1F8(arg0)) != 0 || func_8411F878(func_8411E1F8(arg0)) != 0) func_841125F4(arg0, 0);
                else func_841125F4(arg0, 1);
            } else {
                func_84111348(arg0, 0);
                if (func_8411F82C(func_8411E1F8(arg0)) != 0 || func_8411F878(func_8411E1F8(arg0)) != 0) func_841125F4(arg0, 0);
                else func_841125F4(arg0, 1);
            }
        }
        break;
    case 96:
        if (func_8411F794(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F7E0(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F8C4(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            func_8411FEE8(61);
            D_841911E0->unk_98 = D_84183C54[func_8003570C() % 6U];
            func_84111348(arg0, 0);
            func_841125F4(arg0, 0);
        }
        break;
    case 97:
        if (func_8411F794(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F7E0(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F8C4(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F82C(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            func_8411FEE8(61);
            func_84111348(arg0, 7);
            func_841125F4(arg0, 0);
        }
        break;
    case 98:
        if (func_8411F794(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F7E0(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F8C4(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F878(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F82C(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            func_8411FEE8(100);
            func_84111348(func_8411F750(func_8411E1F8(arg0)), 14);
            func_841125F4((void *)func_8411E164(arg0), 0);
arg0->callbacks[D_841911F4] = D_84183D50;
        }
        break;
    case 100:
        func_8411FEE8(80);
        func_84111348(arg0, 28);
        func_841125F4((void *)D_8419120C, 0);
        func_841125F4((void *)D_84191208, 0);
        break;
    case 99:
        if (func_8411F794(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F7E0(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F8C4(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F878(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (func_8411F82C(func_8411E1F8(arg0)) != 0) blocked = 1;
        if (blocked == 0) {
            BattleAnim_LoadSpeciesCameraPreset(arg0);
            func_8411FEE8(50);
            D_841911E0->unk_98 = 39;
            func_84111348(arg0, 12);
            func_841125F4((void *)func_8411E164(arg0), 0);
            func_841125F4(arg0, 0);
        }
        break;
    }
    if (blocked != 0) arg0->callbacks[D_841911F4] = D_84183D50;
}

void func_84114600(ActivePokemon *arg0) {
    extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
    extern void func_800231A0(int, u32, s32, ...);
    ActivePokemon *result;

    result = func_8411E164(arg0);
    func_84108728(arg0->unk_618, arg0, result);
    if ((D_84193DD0[9] & 7) == 1) {
        func_800231A0(arg0->unk_618,
            arg0->unk_658, 2, arg0);
        return;
    }
    func_800231A0(arg0->unk_618,
        arg0->unk_658, 0, arg0);
}

extern void func_800231A0(int, u32, s32, ...);
void func_84114678(ActivePokemon *arg0) {
    if (((*(u8 *)((u8 *)(D_84193DD0) + (9))) & 7) == 1) {
        func_800231A0((arg0->unk_618), (arg0->unk_658), 2, arg0);
        return;
    }
    func_800231A0((arg0->unk_618), (arg0->unk_658), 0, arg0);
}

extern ActivePokemon *func_8411E164(ActivePokemon *);
void BattleAnim_ApplyAnimationRecord(ActivePokemon *arg0, s32 index) {
    u8 *entry;

    Port_XcheckAnimationRecord(arg0 == D_84191208, index);

    entry = arg0->animationRecords + index * 20;
    arg0->unk_616 = entry[0];
    arg0->unk_617 = entry[1];
    arg0->unk_619 = entry[11];
    arg0->unk_61A = entry[10];
    arg0->unk_61B = entry[6];
    arg0->unk_620 = entry[9];
    arg0->unk_61C = entry[2];
    arg0->unk_61D = entry[3];
    arg0->unk_628 = entry[12];
    arg0->unk_62A = entry[13];
    arg0->unk_62C = entry[14];
    arg0->unk_661 = entry[15];
    ((ActivePokemon *)func_8411E164(arg0))->unk_628 = (((ActivePokemon *)func_8411E164(arg0))->animationRecords)[index * 20 + 16];
    ((ActivePokemon *)func_8411E164(arg0))->unk_62A = (((ActivePokemon *)func_8411E164(arg0))->animationRecords)[index * 20 + 17];
    ((ActivePokemon *)func_8411E164(arg0))->unk_62C = (((ActivePokemon *)func_8411E164(arg0))->animationRecords)[index * 20 + 18];
    ((ActivePokemon *)func_8411E164(arg0))->unk_661 = (((ActivePokemon *)func_8411E164(arg0))->animationRecords)[index * 20 + 19];
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void BattleAnim_ApplyAnimationRecord(ActivePokemon *, s32);
extern s32 func_8411DC80(u16, s32 *, s32);
void func_84114804(ActivePokemon *arg0) {
    u8 id;
    if ((arg0->unk_7EC & 1) == 0) {
        BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849B6 + Port_MoveShow_Camera(arg0->unk_618, 0) * 8)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        id = arg0->unk_618;
        if (id == 0x39) { arg0->unk_61F = 10; }
        else if (id == 0x42) { arg0->unk_61F = 4; }
        else if (id == 0x45) { arg0->unk_61F = 8; }
        else if (id == 0x60) { arg0->unk_61F = 13; }
        else if (id == 0x61) { arg0->unk_61F = 6; }
        else if (id == 0x68) { arg0->unk_61F = 7; }
        else if (id == 0x6E && func_8411DC80(arg0->displayObject.modelId, D_841839EC, 6) == 0) {
            arg0->unk_61F = 12;
        }
        else if (arg0->unk_618 == 0x7F) { arg0->unk_61F = 14; }
        else if (arg0->unk_618 == 0xB9) { arg0->unk_61F = 25; }
        else if (arg0->unk_618 == 0xE5) { arg0->unk_61F = 19; }
        else if (arg0->unk_618 == 0x6B) { arg0->unk_61F = 9; }
        else if (arg0->unk_618 == 0xBB) { arg0->unk_61F = 26; }
        else if (arg0->unk_618 == 0xC2) { arg0->unk_61F = 24; }
        else { arg0->unk_61F = 0xFF; }
        BattleAnim_ApplyAnimationRecord(arg0, Port_MoveShow_Motion(arg0->unk_618) - 1);
    }
}

void BattleAnim_Dispatch_015(ActivePokemon *arg0) {
    (arg0->unk_618) = (u8) (*(u8 *)((u8 *)(D_84193DD0) + (8)));
    func_84111C44();
    func_841134A0(arg0);
    (arg0->unk_7F6) = 5;
    (arg0->unk_7E8) = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112E40(ActivePokemon *arg0);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_84114A04(ActivePokemon *a){s32 i;if(!func_84113430(a))return;if(a->unk_618==164)func_84112E40(a);else func_84112EAC(a);func_84114804(a);func_841126C8(a);if(D_841911E0->unk_98!=33){if(a->unk_618==19){D_841911E0->unk_98=14;func_84111348(a,5);}else if(a->unk_618==57)func_84111348(a,13);else if(a->unk_618==127)func_84111348(a,3);else if(a->unk_618==229)func_84111348(a,17);else func_84111348(a,0);}if(a->unk_618==19)a->unk_7F4|=8;a->unk_7E8=0;if(a->unk_619<0){a->unk_7E8=a->unk_619;func_841120AC(a,251,-a->unk_7E8);}a->unk_7F6=0;a->unk_61A=a->unk_61A-a->unk_61B;a->unk_619=a->unk_619-a->unk_61B;func_8411FEE8(600);if(a->unk_618==156)func_841120AC(a,251,a->unk_619);else if(a->unk_618==173){i=func_8411E1F8(a);if((*(u16 *)((u8 *)D_84193DD0+(i<<4)+16)&7)!=0)func_84112324(a);}a->callbacks[D_841911F4] = D_84183D50;}

extern void func_80023A3C(s32, s32, s32);
extern void func_80030420(s32, s32, u32, s32);
extern void func_8003F4E8();
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108A10(ActivePokemon *);
extern void func_84108E00(ActivePokemon *, s32);
extern void func_8410B578(f32 arg0);
extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern s32 func_8411DC80(u16, s32 *, s32);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateMoveTimeline(ActivePokemon *arg0) {
    if (arg0->unk_7E8 == 0) {
        func_80030420((u8)func_8411E1F8(arg0), arg0->unk_618, arg0->displayObject.modelId, 0);
        func_84111D64(arg0, arg0->unk_616);
        func_84111E50(arg0, arg0->unk_617);
        func_84111E80(arg0, arg0->unk_61B);
        func_84111DB4(arg0, arg0->unk_61B);
        if (arg0->unk_618 == 185) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        if (arg0->unk_618 == 173 && (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) func_84112324(arg0);
    }
    if (arg0->unk_7E8 == arg0->unk_620 && (D_84193DD0[9] & 8) != 0) {
        func_80023A3C(15, 0, 0);
        func_8410890C(252, arg0);
    }
    if (arg0->unk_619 + 1 == arg0->unk_7E8 && D_841911E0->unk_98 == 4) D_841911E0->unk_88 = 60.0f;
    if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0 && arg0->unk_619 + 1 == arg0->unk_7E8 && arg0->unk_618 != 156) func_84108E00(arg0, 2);
    if (arg0->unk_619 == arg0->unk_7E8) {
        if (arg0->unk_618 == 226 && (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) {
            func_84112290(arg0);
            func_84108A10(arg0);
        }
        if (arg0->unk_618 != 185 && arg0->unk_618 != 187) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        func_8410B578(0.0f);
        if (arg0->unk_618 == 89 || arg0->unk_618 == 90) func_8410B578(45.0f);
        if (arg0->unk_618 == 222 || arg0->unk_618 == 175 || arg0->unk_618 == 218 || arg0->unk_618 == 216) func_8410B578(55.0f);
        if (arg0->unk_618 == 106) func_8003F4E8(arg0, 1);
        if (func_8411DC80(arg0->unk_618, D_841839E0, 10) != 0) arg0->displayObject.unk_000.unk_02 |= 2;
        if (arg0->unk_618 == 110) {
            if (func_8411DC80(arg0->displayObject.modelId, D_841839EC, 6) == 0) func_84114600(arg0);
            else func_84114678(arg0);
        } else if (arg0->unk_618 == 122) {
            if (func_8411DC80(arg0->displayObject.modelId, D_841839F4, 14) == 0) func_84114600(arg0);
            else func_84114678(arg0);
        } else if (arg0->unk_618 == 205) {
            if (func_8411DC80(arg0->displayObject.modelId, D_84183A04, 6) == 0) func_84114600(arg0);
            else func_84114678(arg0);
        } else if (arg0->unk_618 == 174) {
            if ((D_84193DD0[9] & 128) != 0) func_84114600(arg0);
        } else func_84114600(arg0);
    }
    if (arg0->unk_619 + 15 == arg0->unk_7E8 && arg0->unk_618 == 243) func_8003F4E8(arg0, 2);
    if (arg0->unk_619 + 1 == arg0->unk_7E8 && (arg0->unk_618 == 232 || arg0->unk_618 == 231 || arg0->unk_618 == 211)) func_8003F4E8(arg0, 2);
    if (func_8411DC80(arg0->unk_618, D_84183A18, 14) == 0) {
        if ((s32) arg0->unk_61A - 30 >= arg0->unk_619) {
            if (arg0->unk_619 == arg0->unk_7E8) func_84112564(arg0);
        } else {
            if (arg0->unk_7E8 == 0) func_84112564(arg0);
        }
    } else {
        if (arg0->unk_618 == 153 || arg0->unk_618 == 120) {
            if (arg0->unk_61A < arg0->unk_619 + 30) {
                if (arg0->unk_619 == arg0->unk_7E8) func_84112564(arg0);
            } else {
                if (arg0->unk_619 + 30 == arg0->unk_7E8) func_84112564(arg0);
            }
        }
        if (arg0->unk_618 == 135) {
            if (arg0->unk_61A < arg0->unk_619 + 70) {
                if (arg0->unk_619 == arg0->unk_7E8) func_84112564(arg0);
            } else {
                if (arg0->unk_619 + 70 == arg0->unk_7E8) func_84112564(arg0);
            }
        }
        if (arg0->unk_618 == 208) {
            if (arg0->unk_61A < arg0->unk_619 + 54) {
                if (arg0->unk_619 == arg0->unk_7E8) func_84112564(arg0);
            } else {
                if (arg0->unk_619 + 54 == arg0->unk_7E8) func_84112564(arg0);
            }
        }
        if (arg0->unk_618 == 234 || arg0->unk_618 == 235 || arg0->unk_618 == 236) {
            if (arg0->unk_61A < arg0->unk_619 + 95) {
                if (arg0->unk_619 == arg0->unk_7E8) func_84112564(arg0);
            } else {
                if (arg0->unk_619 + 95 == arg0->unk_7E8) func_84112564(arg0);
            }
        }
    }
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            arg0->unk_7F4 &= 0xFFF7;
            arg0->unk_7F4 &= 0xFFFE;
            arg0->unk_7F6 = 4;
            func_84111BEC(arg0);
            if (arg0->unk_618 == 185 || arg0->unk_618 == 104) arg0->displayObject.materialAlpha = 255;
        }
    } else {
        if (arg0->unk_618 == 173 && (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) func_84112418(arg0);
        else {
            if (ModelAnim_IsFinished(arg0) != 0) func_84112158(arg0, 251);
        }
        if (arg0->unk_61A == arg0->unk_7E8) {
            arg0->unk_7F4 &= 0xFFF7;
            arg0->unk_7F4 &= 0xFFFE;
            arg0->unk_7F6 = 4;
            func_84111BEC(arg0);
            if (arg0->unk_618 == 185 || arg0->unk_618 == 104) arg0->displayObject.materialAlpha = 255;
        }
    }
    if (arg0->unk_618 == 185) {
        if (arg0->unk_7E8 > 0) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    } else if (arg0->unk_618 == 187) {
        if (arg0->unk_619 + 51 == arg0->unk_7E8) BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        if (arg0->unk_7E8 >= arg0->unk_619 + 51) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    } else {
        if (arg0->unk_7E8 >= arg0->unk_619) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
}

extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern void func_80023A3C(s32, s32, s32);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84112564(ActivePokemon *arg0);
extern void func_84112580(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164();
void BattleAnim_UpdateTimedFinishPhase(ActivePokemon *object) {
    ActivePokemon *arg0 = object;
    if (arg0->unk_619 == arg0->unk_7E8) {
        func_84112564(arg0);
        func_84112580(arg0);
        if (D_841911E0->unk_98 == 4) D_841911E0->unk_88 = 60.0f;
        func_84108728(arg0->unk_618, arg0, func_8411E164(arg0));
        func_80023A3C(12, arg0->displayObject.modelId, 0);
        func_841122D4(arg0);
        func_8410890C(256, arg0);
        arg0->unk_7F4 |= 0x40;
    }
    func_84112418(arg0);
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            arg0->unk_7F4 &= ~1;
            arg0->unk_7F6 = 4;
            func_84111BEC(arg0);
        }
    } else {
        if (arg0->unk_61A == arg0->unk_7E8) {
            arg0->unk_7F4 &= ~1;
            arg0->unk_7F6 = 4;
            func_84111BEC(arg0);
        }
    }
}

extern void BattleAnim_UpdateTimedFinishPhase(ActivePokemon *);
void BattleAnim_Dispatch_017(ActivePokemon *arg0) {
    if ((func_841133EC(arg0) == 0) && ((arg0->unk_7F6) == 0)) {
        if ((arg0->unk_618) == 0x9C) {
            BattleAnim_UpdateTimedFinishPhase(arg0);
            return;
        }
        BattleAnim_UpdateMoveTimeline(arg0);
    }
}

void BattleAnim_Dispatch_043(ActivePokemon *arg0) {
    (arg0->unk_618) = 0x13;
    func_84111C44();
    func_841134A0(arg0);
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_ApplyAnimationRecord(ActivePokemon *, s32);
void func_841155B0(ActivePokemon *arg0) {
    if ((arg0->unk_7EC & 1) == 0) {
        arg0->unk_61F = 3;
        BattleAnim_ApplyAnimationRecord(arg0, 0x100);
    }
}

extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_044(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) return;
    func_84112EAC((void *)arg0);
    func_841155B0(arg0);
    func_841126C8(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(0x258);
    if (D_841911E0->unk_98 != 0x21) {
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 3);
    }
    func_84111E50(arg0, arg0->unk_617);
    func_84111D64(arg0, arg0->unk_616);
    func_84111E80(arg0, 0);
    func_84111DB4(arg0, 0);
    func_80030420(func_8411E1F8(arg0) & 0xFF, 0x13, arg0->displayObject.modelId, 4);
    arg0->unk_7F6 = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_841088CC(s32, ActivePokemon *, ActivePokemon *);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void func_800231A0(int, u32, s32, ...);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164();
extern void func_841206D0(ActivePokemon *);
extern u8 * D_84193DD0;
void BattleAnim_UpdateAscentPhase(ActivePokemon *arg0) {
    ActivePokemon *a = arg0;
    s32 trigger;
    s32 elapsed;
    if (ModelAnim_IsFinished(a) != 0) func_84112158(arg0, 262);
    trigger = a->unk_619;
    elapsed = a->unk_7E8;
    if (trigger == elapsed) {
        func_84112564(arg0);
        func_841088CC(a->unk_618, a, func_8411E164(arg0));
        func_800231A0(D_84193DD0[8], a->unk_658, 4);
        BattleAnim_InitMovementByType(a, a->unk_61F);
    }
    trigger = a->unk_619;
    elapsed = a->unk_7E8;
    if (elapsed >= trigger) BattleAnim_UpdateMovementByType(a, a->unk_61F);
    if (a->displayObject.unk_024.y - a->unk_650 >= 200.0f) {
        func_84112564(arg0);
        a->displayObject.unk_024.y = a->unk_650 + 200.0f;
        func_841206D0(a);
        a->unk_7E8 = 0;
        a->unk_7F6 = 1;
        func_84112158(arg0, 262);
    }
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *, s32);
extern void func_8411FEE8(s32);
void func_841157D8(ActivePokemon *arg0) {
    s16 var_v0;

    var_v0 = ((ActivePokemon *)arg0)->unk_7E8;
    if (var_v0 == 1) {
        D_841911E0->unk_98 = 8;
        func_84111348(arg0, 0xF);
        var_v0 = ((ActivePokemon *)arg0)->unk_7E8;
    }
    if (var_v0 == 0x1E) {
        func_8411FEE8(0);
    }
    if (ModelAnim_IsFinished(arg0) != 0) {
        func_84112158(arg0, 0x106);
    }
}

extern void BattleAnim_UpdateAscentPhase(ActivePokemon *);
extern void func_841157D8(ActivePokemon *);
void BattleAnim_Dispatch_045(ActivePokemon *arg0) {
    s8 temp_v0;

    if (func_841133EC(arg0) == 0) {
        if ((arg0->unk_618) == 0x13) {
            func_841139D0(func_8411E164(arg0));
        }
        temp_v0 = (arg0->unk_7F6);
        switch (temp_v0) {                          /* irregular */
        case 0:
            BattleAnim_UpdateAscentPhase(arg0);
            return;
        case 1:
            func_841157D8(arg0);
            break;
        }
    }
}

void BattleAnim_Dispatch_050(ActivePokemon *arg0) {
    (arg0->unk_618) = 0x5B;
    func_84111C44();
    func_841134A0(arg0);
    func_8411FEE8(0x258);
    (arg0->unk_7F6) = 5;
    (arg0->unk_7E8) = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
}

void func_84115940(ActivePokemon *arg0) {
    if (!((arg0->unk_7EC) & 1)) {
        (D_841911E0->unk_98) = 0x10;
        (arg0->unk_61F) = 5;
        BattleAnim_ApplyAnimationRecord(arg0, 0x102);
    }
}

extern f32 func_8411E1B4(ActivePokemon *);
extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_8411EE74();
void func_84115988(ActivePokemon *arg0) {
    if (ModelAnim_IsFinished(arg0)) {
        func_84111E50(arg0, *(s8 *)(arg0->animationRecords + 0x139D));
        func_84111D64(arg0, *(u8 *)(arg0->animationRecords + 0x139C));
    }
    if (arg0->displayObject.unk_024.y <= -func_8411E1B4(arg0) * 3.0f) {
        arg0->displayObject.unk_000.unk_02 &= ~2;
        func_8411EE74(arg0);
        arg0->unk_7F6 = 3;
        arg0->unk_7E8 = 0;
    }
}

void func_84115A24(ActivePokemon *arg0)
{
  if (ModelAnim_IsFinished(arg0) != 0) // PORT: was PORT_MISSING_ARG (retail's a0 is still arg0)
  {
    (arg0->displayObject.unk_000.unk_02) = (u8) (((arg0->displayObject.unk_000.unk_02)) & 0xFFFD);
    (arg0->unk_7F6) = 3;
    (arg0->unk_7E8) = 0;
  }
  if (arg0)
  {
  }
}

extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_051(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) return;
    func_84112EAC((void *)arg0);
    func_84115940(arg0);
    func_841126C8(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(0x258);
    arg0->unk_7F6 = 0;
    if (D_841911E0->unk_98 != 0x21) {
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
    }
    func_84112218(arg0, 0xFB, Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04) - 0xF); // PORT: end frame (raw BE curve data)
    func_80030420(func_8411E1F8(arg0) & 0xFF, 0x5B, arg0->displayObject.modelId, 4);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern s32 func_8411E140(ActivePokemon *);
extern void func_800231A0(int, u32, s32, ...);
extern void func_841088CC(s32, ActivePokemon *, ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern s32 func_841133EC(ActivePokemon *arg0);
// PORT: func_84115A24 is declared by the port (merge)
extern ActivePokemon *func_8411E164();
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
void BattleAnim_UpdateBurrowTransition(ActivePokemon *arg0) {
    if (func_841133EC(arg0) != 0) return;
    switch (arg0->unk_7F6) {
    case 0:
        if (arg0->unk_7E8 == 25) arg0->unk_7F6 = 1;
        break;
    case 1:
        if (!(arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) {
            BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
            func_841088CC(arg0->unk_618, arg0, func_8411E164(arg0));
        }
        if (D_841911E0->unk_98 != 33) {
            D_841911E0->unk_98 = 16;
            func_84111348(arg0, 2);
        }
        func_84111E50(arg0, arg0->unk_617);
        func_84111D64(arg0, arg0->unk_616);
        func_84111E80(arg0, 0);
        func_84111DB4(arg0, 0);
        func_84112564(arg0);
        func_800231A0(arg0->unk_618, arg0->unk_658, 4);
        arg0->unk_7F6 = 2;
        arg0->unk_7F4 |= 16;
        break;
    case 2:
        if (!(arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
        if ((arg0->displayObject.modelId == 50 || arg0->displayObject.modelId == 51)) func_84115A24(arg0);
        else func_84115988(arg0);
        break;
    case 3:
        if (arg0->unk_7E8 == 30) {
            func_84111BEC(arg0);
            arg0->displayObject.unk_01E.y = func_8411E140(arg0);
        }
        break;
    }
}

void BattleAnim_Dispatch_106(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    (arg0->unk_618) = 0x5B;
    func_84111C44();
    func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

void func_84115D4C(ActivePokemon *arg0) { if ((arg0->unk_7EC & 1) == 0) { s32 index = (s32) arg0->unk_618 - 1; D_841911E0->unk_98 = 14; arg0->unk_61F = 255; BattleAnim_ApplyAnimationRecord(arg0, index); } }

extern void func_84108A10(ActivePokemon *);
void func_84115D98(ActivePokemon *arg0) {
    s16 temp_v0;

    temp_v0 = (arg0->displayObject.modelId);
    if ((temp_v0 == 0x32) || (temp_v0 == 0x33)) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            func_84108A10(arg0);
            func_84111BEC(arg0);
            (arg0->unk_7F6) = 1;
        }
    } else if ((arg0->unk_7E8) == 0x19) {
        func_84108A10(arg0);
        func_84111BEC(arg0);
        (arg0->unk_7F6) = 1;
    }
}

extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_107(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) {
        return;
    }
    func_84115D4C(arg0);
    func_841126C8(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(0x258);
    if (D_841911E0->unk_98 != 0x21) {
        func_84111348(arg0, 6);
    }
    func_84111E50(arg0, arg0->unk_617);
    func_84111D64(arg0, arg0->unk_616);
    func_84111DB4(arg0, arg0->unk_61B);
    func_84111E80(arg0, 0);
    func_80030420(func_8411E1F8(arg0) & 0xFF, 0x5B, arg0->displayObject.modelId, 0);
    arg0->unk_7F6 = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_800231A0(int, u32, s32, ...);
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
void BattleAnim_Dispatch_108(ActivePokemon *arg0) {
    ActivePokemon *result;
    if (func_841133EC(arg0) != 0) return;
    if (arg0->unk_7F6 != 0) return;
    if (arg0->unk_7E8 == 2) {
        if ((arg0->displayObject.modelId != 0x32) && (arg0->displayObject.modelId != 0x33)) {
            result = func_8411E164(arg0);
            func_84108728(arg0->unk_618, arg0, result);
        }
        func_800231A0(arg0->unk_618, arg0->unk_658, 0);
        func_84112564(arg0);
        arg0->unk_7F4 &= 0xFFEF;
    }
    func_84115D98(arg0);
}

extern u8 * D_84193DD0;
void BattleAnim_Dispatch_057(ActivePokemon *arg0) {
    (arg0->unk_618) = (u8) (*((u8 *) (((u8 *) D_84193DD0) + 8)));
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    func_84111C44();
    func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}


/* mkdraft:func_84116010 begin */


void func_84116010(ActivePokemon *arg0) {
    s32 index;

    if ((arg0->unk_7EC & 1) == 0) {
        if (*(u16 *)(D_84193DD0 + 4) == 0x16) {
            index = 0xFF;
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x17) {
            index = 0x101;
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x18) {
            index = 0x103;
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x19) {
            index = 0x104;
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x16) {
            BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16((const u8 *)&D_84185196)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x17) {
            BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16((const u8 *)&D_8418519E)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x18) {
            BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16((const u8 *)&D_841851A6)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        }
        if (*(u16 *)(D_84193DD0 + 4) == 0x19) {
            BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16((const u8 *)&D_841851AE)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        }
        arg0->unk_61F = 0xFF;
        BattleAnim_ApplyAnimationRecord(arg0, index);
    }
}
/* mkdraft:func_84116010 end */

extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_058(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) return;
    func_84112EAC((void *)arg0);
    func_841126C8(arg0);
    func_84116010(arg0);
    if (D_841911E0->unk_98 != 0x21) func_84111348(arg0, 0);
    func_84111E50(arg0, arg0->unk_617);
    func_84111D64(arg0, arg0->unk_616);
    func_84111DB4(arg0, arg0->unk_61B);
    func_84111E80(arg0, 0);
    if (arg0->unk_61A == 0) {
        arg0->unk_7E8 = arg0->unk_61B - 1;
        func_8411FEE8(0x258);
    } else {
        arg0->unk_7E8 = arg0->unk_61B;
        func_8411FEE8(0x258);
    }
    func_80030420(func_8411E1F8(arg0) & 0xFF, arg0->unk_618, arg0->displayObject.modelId, 4);
    arg0->unk_7F6 = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_841088CC(s32, ActivePokemon *, ActivePokemon *);
extern void func_8003F4E8();
extern void func_800231A0(int, u32, s32, ...);
extern void func_8410B578(f32 arg0);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
extern u8 * D_84193DD0;
void func_84116248(ActivePokemon *arg0) {
    ActivePokemon *a = arg0;
    if (a->unk_619 == a->unk_7E8) {
        func_84112564(arg0);
        func_841088CC(a->unk_618, a, func_8411E164(arg0));
        if (D_841911E0->unk_98 == 4) {
            D_841911E0->unk_88 = 60.0f;
        }
        func_8410B578(0.0f);
        if (D_84193DD0[8] == 0x59) {
            func_8410B578(45.0f);
        }
        if (D_84193DD0[8] == 0x6A) {
            func_8003F4E8(a, 1);
        }
        func_800231A0(a->unk_618, a->unk_658, 4);
    }
    if (a->unk_61A == 0) {
        if (ModelAnim_IsFinished(a)) {
            func_8411FEE8(0);
            func_841206D0(a);
            a->unk_7E8 = 0;
            a->unk_7F6 = 1;
        }
    } else {
        if (ModelAnim_IsFinished(a)) {
            func_84112158(arg0, 0xFB);
        }
        if (a->unk_61A == a->unk_7E8) {
            func_8411FEE8(0);
            func_841206D0(a);
            a->unk_7E8 = 0;
            a->unk_7F6 = 1;
        }
    }
}

extern void func_84112158(ActivePokemon *, s32);
void BattleAnim_Dispatch_059(ActivePokemon *arg0) {
    extern void func_84116248(ActivePokemon *);

    if (func_841133EC(arg0) == 0) {
        s8 temp_v0 = arg0->unk_7F6;
        switch (temp_v0) {
        case 0:
            func_84116248(arg0);
            return;
        case 1:
            if (ModelAnim_IsFinished(arg0) != 0) {
                func_84112158(arg0, 0xFB);
            }
            break;
        }
    }
}

void func_84116410(ActivePokemon *arg0) {
    if ((arg0->unk_7EC & 1) == 0) {
        s32 index = arg0->unk_618 - 1;
        arg0->unk_616 = *(u8 *)(arg0->animationRecords + (index * 0x14));
        BattleAnim_ApplyAnimationRecord(arg0, index);
    }
}

extern s32 func_8006456C(s32);
extern void func_84108A10(ActivePokemon *);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_84116460(ActivePokemon *arg0) {
    f64 reservation;
    u8 index;
    s32 value;

    arg0->unk_618 = D_84193DD0[8];
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x258);
    arg0->unk_65C = *(u16 *)(((u8 (*)[0x10])D_84193DD0)[func_8411E1F8(arg0)] + 0xC);
    index = func_8411E1F8(arg0);
    value = Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(*(u16 *)(((u8 (*)[0x10])D_84193DD0)[func_8411E1F8(arg0)] + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)(((u8 (*)[0x10])D_84193DD0)[index] + 0x18), value);
    func_84108A10(arg0);
    func_841126C8(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
// PORT: func_800427B8 is declared in port_types.h
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
void BattleAnim_Dispatch_156(ActivePokemon *arg0) {
    func_841139D0(func_8411E164(arg0));
    if (func_800427B8(arg0->unk_5C0) != 0) {
        func_841126C8(arg0);
        func_84111C44();
        func_84112EAC(arg0);
        func_84112EDC(arg0);
        func_84116410(arg0);
        arg0->unk_7F6 = 1;
        arg0->unk_7E8 = 0;
        BattleAnim_SelectCameraPreset(D_841911E0,
            Port_ReadBE16(D_841849B6 + Port_MoveShow_Camera(arg0->unk_618, 0) * 8)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        func_84111348(arg0, 0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_80030420(s32, s32, u32, s32);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_84112564(ActivePokemon *);
extern void func_8411FEE8(s32);
void func_84116604(ActivePokemon *arg0) {
    if (func_84113430(arg0) != 0) {
        func_84111E50(arg0, arg0->unk_617);
        func_84111D64(arg0, arg0->unk_616);
        func_84111E80(arg0, arg0->unk_61B);
        func_84111DB4(arg0, arg0->unk_61B);
        if (arg0->unk_61A == 0) {
            arg0->unk_7E8 = arg0->unk_61B - 1;
            func_8411FEE8(0x258);
        } else {
            arg0->unk_7E8 = arg0->unk_61B;
            func_8411FEE8(0x258);
        }
        func_84112564(arg0);
        arg0->unk_7F6 = 3;
        func_80030420(func_8411E1F8(arg0) & 0xFF, arg0->unk_618, arg0->displayObject.modelId, 0);
    }
}

extern void func_800231A0(int, u32, s32, ...);
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern void func_8410B578(f32 arg0);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
extern u8 * D_84193DD0;
void func_841166C4(ActivePokemon *arg0) {
    if (arg0->unk_619 == arg0->unk_7E8) {
        BattleCameraController *state = D_841911E0;
        if (state->unk_98 == 4) state->unk_88 = 60.0f;
        func_8410B578(0.0f);
        if ((D_84193DD0[9] & 7) == 1) func_800231A0(arg0->unk_618, arg0->unk_658, 2);
        else func_800231A0(arg0->unk_618, arg0->unk_658, 0);
        func_84108728(arg0->unk_618, arg0, func_8411E164(arg0));
    }
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished(arg0) != 0) {
            func_841206D0(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 4;
            func_8411FEE8(0);
        }
    } else {
        if (ModelAnim_IsFinished(arg0) != 0) func_84112158(arg0, 0xFB);
        if (arg0->unk_61A == arg0->unk_7E8) {
            func_841206D0(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 4;
            func_8411FEE8(0);
        }
    }
}

extern void BattleAnim_SetAnimationAndFrame(ActivePokemon *, s32, s32, s32);
extern u8 * D_84193DD0;
void func_84116808(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
        case 1:
            arg0->unk_618 = D_84193DD0[8];
            arg0->unk_7EA = 0;
            arg0->unk_7F6 = 2;
            break;
        case 2:
            func_84116604(arg0);
            break;
        case 3:
            func_841166C4(arg0);
            break;
        case 4:
            BattleAnim_SetAnimationAndFrame(arg0, arg0->unk_616, arg0->unk_617, arg0->unk_61A);
            break;
    }
}

extern u32 func_8003570C(void);
void func_841168A0(ActivePokemon *arg0) {
    extern u16 D_84183BDC[6];
    extern u32 func_8003570C(void);
    s32 sp1C;

    if ((arg0->unk_7EC & 1) == 0) {
        sp1C = arg0->unk_618 - 1;
        D_841911E0->unk_98 =
            *(u16 *)((u8 *)&D_84183BDC +
                ((func_8003570C() % 6) * 2));
        arg0->unk_61F = 0xFF;
        BattleAnim_ApplyAnimationRecord(arg0, sp1C);
    }
}

void BattleAnim_Dispatch_113(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    (arg0->unk_7F6) = 5;
    (arg0->unk_618) = 1;
    func_841136E8(arg0);
    func_84111C44();
    func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_114(ActivePokemon *arg0) {
    if (func_84113430(arg0) != 0) {
        func_84112EAC(arg0);
        arg0->unk_7F6 = 0;
        func_841168A0(arg0);
        func_841126C8(arg0);
        func_84111348(arg0, 0);
        func_84111E50(arg0, arg0->unk_617);
        func_84111D64(arg0, arg0->unk_616);
        func_84111E80(arg0, 0);
        func_84111DB4(arg0, arg0->unk_61B);
        arg0->unk_7E8 = arg0->unk_61B;
        func_8411FEE8(0x258);
        func_84112564(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
void func_84116A3C(ActivePokemon *arg0) {
    if (arg0->unk_61A == 0) {
        if (ModelAnim_IsFinished((void *)arg0)) {
            func_8411FEE8(0);
            func_841206D0(arg0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 1;
        }
    } else if (arg0->unk_61A == arg0->unk_7E8) {
        func_841206D0(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        func_8411FEE8(0);
    }
}

s32 func_841133EC(ActivePokemon *arg0);
s32 func_841133EC(ActivePokemon *);

void func_84116AC4(ActivePokemon *arg0)
{
  if ((func_841133EC(arg0) == 0) && (((arg0->unk_7F6)) == 0))
  {
    if (((arg0->unk_619)) == ((arg0->unk_7E8)))
    {
      func_84108728(arg0->unk_618, arg0, func_8411E164(arg0));
      func_800231A0(0x12C, (arg0->unk_658), 0);
    }
    func_84116A3C(arg0);
  }
}

extern ActivePokemon *func_8411E164();
extern ActivePokemon *func_8411E164();
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164();
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
extern void func_800231A0(int, u32, s32, ...);
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern ActivePokemon *func_8411E164();
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern ActivePokemon *func_8411E164();
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);

extern void func_8411FEE8(s32);
extern u8 D_841911F8;
extern u8 * D_84193DD0;
void func_84116B40(ActivePokemon *arg0, s16 arg1) {
    arg0->unk_61A = arg1;
    if (D_84193DD0[9] & 0x10) {
        if (arg0->unk_61A - arg0->unk_620 < 40) {
            arg0->unk_61A += 40 - (arg0->unk_61A - arg0->unk_620);
        }
    }
    if (arg0->unk_619 <= 0) {
        arg0->unk_7E8 = arg0->unk_619 - 1;
    }
    func_8411FEE8(0x258);
    D_841911F8 = 0;
}

void BattleAnim_ConfigureAnimationCamera(ActivePokemon *arg0) {
    if (arg0->unk_7EC & 1) return;
    arg0->unk_619 = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-13];
    arg0->unk_61A = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-10];
    arg0->unk_620 = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-12];
    arg0->unk_61C = (arg0->animationRecords)[5082];
    arg0->unk_61D = (arg0->animationRecords)[5083];
    arg0->unk_628 = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-4];
    arg0->unk_62A = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-3];
    arg0->unk_62C = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-2];
    arg0->unk_661 = (Port_MoveShow_Motion(arg0->unk_618) * 20 + (arg0->animationRecords))[-1];
    if (arg0->unk_618 == 23 || arg0->unk_618 == 34) arg0->unk_61F = 15;
    else if (arg0->unk_618 == 205) arg0->unk_61F = 18;
    else if (func_8411DC80(arg0->unk_618, D_84183A0C, 10) != 0) arg0->unk_61F = 16;
    else if (arg0->unk_618 == 18 || arg0->unk_618 == 46) arg0->unk_61F = 21;
    else arg0->unk_61F = 255;
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 16: case 20: case 75: BattleAnim_SelectCameraPreset(D_841911E0, 40); break;
    case 17: D_841911E0->unk_98 = D_84183BDC[func_8003570C() % 6]; break;
    case 13: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    case 15: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    case 21: D_841911E0->unk_98 = 3; break;
    case 14: case 59: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    case 18: D_841911E0->unk_98 = 3; break;
    case 11: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    case 12: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    case 19: D_841911E0->unk_98 = 22; break;
    default: BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849BA + Port_MoveShow_Camera(arg0->unk_618, 1) * 8)); break; // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    }
}

extern void func_84116B40(ActivePokemon *, s16);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern u8 * D_84193DD0;
// PORT: for unk_619 > 0 the retail code reads `timer` from a stack slot it never wrote (sw skipped by the bgtz); clang
// takes that path as impossible and always passed unk_619 - 1 (0 for the usual unk_619 = 1), so the hit reaction's
// animation started at the wrong frame. ares (Battle Now!, 10 hit reactions, peek at 0x84116EB4) had small positive
// words there every time (7, 0x2D, 0x3C, 0x3D, 1): the N64 takes the unk_7E8 branch. Same case as stadion's Hyper Beam
// strands (Plethron stadion_bugfix_ref 055).
void func_84116EB4(ActivePokemon *arg0) { s16 height; s32 timer; if (arg0->unk_619 <= 0) timer = arg0->unk_619 - 1; else timer = 0; func_84112158(arg0, 0xFE); height = (s16)Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); /* PORT: the curve's end frame (raw big-endian model data; a native read gave 0x6800 for 104, so the hit reaction ended at once) */ if (timer < 0) func_841120AC(arg0, 0xFB, -timer); else func_841120AC(arg0, 0xFB, arg0->unk_7E8); if (height < 0x50) height = 0x50; if ((D_84193DD0[9] & 7) == 2 || (D_84193DD0[9] & 7) == 5) height = (s16)0x3C; func_84116B40(arg0, height); }

void BattleAnim_BeginMoveAnimation(ActivePokemon *arg0) {
    func_8411FEE8(300);
    if (*(u16 *)(D_84193DD0 + 4) == 16 || *(u16 *)(D_84193DD0 + 4) == 20 || *(u16 *)(D_84193DD0 + 4) == 75) {
        arg0->unk_618 = 1;
    } else {
        arg0->unk_618 = D_84193DD0[8];
    }
    if (*(u16 *)(D_84193DD0 + 4) != 18 && *(u16 *)(D_84193DD0 + 4) != 19 && *(u16 *)(D_84193DD0 + 4) != 17) {
        if (D_84193DD0[8] == 18 || D_84193DD0[8] == 46) {
            func_84108A10(arg0);
        }
    }
    func_84111C6C();
    if (arg0->unk_7EC & 1) {
        func_841134A0(arg0);
    } else {
        func_841134D8(arg0);
    }
    if (func_8411DC80(arg0->unk_618, D_841839E0, 10) != 0) {
        arg0->displayObject.unk_000.unk_02 |= 2;
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_ConfigureAnimationCamera(ActivePokemon *);
extern void func_800231A0(int, u32, s32, ...);
extern void func_80030420(s32, s32, u32, s32);
extern u8 func_80062D20(u8);
extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112E40(ActivePokemon *arg0);
extern void func_84116B40(ActivePokemon *arg0, s16 arg1);
extern ActivePokemon *func_8411E164();
extern u8 * D_84193DD0;
void BattleAnim_InitializeCategoryAction(ActivePokemon *arg0) {
    s16 duration;
    if (func_84113430(arg0) == 0) return;
    if (*(u16 *)(D_84193DD0 + 4) != 16 && *(u16 *)(D_84193DD0 + 4) != 20 && *(u16 *)(D_84193DD0 + 4) != 75) func_84112E40(arg0);
    func_84112158(func_8411E164(arg0), 251);
    BattleAnim_ConfigureAnimationCamera(arg0);
    arg0->unk_7F6 = 0;
    arg0->unk_7E8 = 0;
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 17:
        func_84112158(arg0, 251);
        func_841139D0(arg0);
        func_84116B40(arg0, 60);
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        func_800231A0(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 13: case 15: case 21:
        func_84112158(arg0, 254);
        func_84112464(arg0);
        func_84116B40(arg0, 60);
        break;
    case 14: case 59:
        func_84112158(arg0, 254);
        duration = Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); // PORT: end frame (raw BE curve data)
        if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) != 0) func_841139D0(arg0);
        else func_84112158(arg0, 251);
        if (*(u16 *)(D_84193DD0 + 4) == 59) func_84116B40(arg0, 60);
        else func_84116B40(arg0, duration);
        break;
    case 18:
        func_84112464(arg0);
        func_84116B40(arg0, 60);
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        func_800231A0(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 12:
        func_84112158(arg0, 254);
        duration = Port_ModelAnimEndFrame(arg0->displayObject.unk_040.unk_04); // PORT: end frame (raw BE curve data)
        func_84112158(arg0, 251);
        func_84116B40(arg0, duration);
        break;
    case 19:
        func_84112324(arg0);
        func_84116B40(arg0, 60);
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        func_800231A0(arg0->unk_618, arg0->unk_658, 5);
        break;
    case 11:
        func_84112158(arg0, 254);
        func_84112158(arg0, 251);
        func_84112324(arg0);
        func_84116B40(arg0, 60);
        break;
    case 10:
        if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 2) != 0) {
            func_841139D0(arg0);
            func_84116B40(arg0, 60);
        } else if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) != 0) {
            func_841139D0(arg0);
            func_84116B40(arg0, 60);
        } else func_84116EB4(arg0);
        break;
    case 75:
    default:
        func_84116EB4(arg0);
        func_84116B40(arg0, 70);
        break;
    }
    func_841126C8(arg0);
    if (D_841911E0->unk_98 != 33) func_84111348(arg0, 1);
    if (func_80062D20(D_84193DD0[8]) == 77 || func_80062D20(D_84193DD0[8]) == 29 || D_84193DD0[8] == 251 || D_84193DD0[8] == 167) {
        if (D_84193DD0[11] != D_84193DD0[10]) {
            if (D_84193DD0[11] != D_84193DD0[10]) arg0->unk_61A = 40;
        }
    }
    if (arg0->unk_618 == 217 || arg0->unk_618 == 168) {
        if ((D_84193DD0[9] & 64) != 0 || (D_84193DD0[9] & 32) != 0) func_80030420((u8)func_8411E1F8(arg0), arg0->unk_618, arg0->displayObject.modelId, 11);
        else func_80030420((u8)func_8411E1F8(arg0), arg0->unk_618, arg0->displayObject.modelId, 1);
    } else if ((D_84193DD0[9] & 7) == 1) func_80030420((u8)func_8411E1F8(arg0), arg0->unk_618, arg0->displayObject.modelId, 2);
    else func_80030420((u8)func_8411E1F8(arg0), arg0->unk_618, arg0->displayObject.modelId, 1);
arg0->callbacks[D_841911F4] = D_84183D50;
    func_84113920(arg0);
}

void func_841175D4(ActivePokemon *arg0) {
    extern f32 func_8413D358(s32);
    extern u8 D_841911F8;
    s32 temp_v0;

    if ((func_8413D358(func_8411E1F8(arg0) & 0xFF) == 0.0f) &&
        (D_841911F8 == 0)) {
        temp_v0 = ((ActivePokemon *)arg0)->unk_7E8 + 0x32;
        if (temp_v0 < (s32)((ActivePokemon *)arg0)->unk_61A) {
            ((ActivePokemon *)arg0)->unk_61A = (u8)temp_v0;
        }
        D_841911F8 = 1;
    }
}

void func_84117648(ActivePokemon *arg0) {
    s32 state;
    func_841175D4(arg0);
    state = arg0->unk_61A;
    if (state == 0xF) {
        if (arg0->unk_7E8 == state) {
            func_84111BEC(arg0);
            arg0->unk_7E8 = 0x12C;
            arg0->unk_7F6 = 1;
        }
    } else if (arg0->unk_7E8 == state) {
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        func_84111BEC(arg0);
        arg0->unk_7E8 = 0x12C;
        arg0->unk_7F6 = 1;
    }
}

extern void func_80023A3C(s32, s32, s32);
extern void func_8410890C(s32, ActivePokemon *);
void func_841176E0(ActivePokemon *arg0) {
    if (((arg0->unk_7E8) == (arg0->unk_619)) && ((*(u8 *)((u8 *)(D_84193DD0) + (9))) & 0x10)) {
        func_80023A3C(0x10, 0, 0);
        func_8410890C(0xFD, arg0);
    }
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
void BattleAnim_UpdateMoveFramesAndCamera(ActivePokemon *arg0) {
    if (arg0->unk_618 == 199) arg0->unk_61A = 120;
    if (arg0->unk_618 == 205) arg0->unk_61A = 90;
    if (arg0->unk_618 == 18) arg0->unk_61A = 50;
    if (arg0->unk_618 == 46) arg0->unk_61A = 50;
    if (arg0->unk_618 == 180) arg0->unk_61A = 120;
    if (arg0->unk_618 == 193) {
        arg0->unk_61A = 80;
        arg0->unk_619 = 0;
        if (arg0->unk_7E8 % 12 == 0) {
            if (arg0->unk_7E8 < 37) {
                D_841911E0->unk_98 = D_84183C6C[arg0->unk_7E8 / 12];
                func_84111348(arg0, 1);
            }
        }
    }
}

extern void func_8410B578(f32 arg0);
extern u8 * D_84193DD0;
void func_84117880(ActivePokemon *arg0) {
    if ((s8) arg0->unk_619 + 1 != arg0->unk_7E8) return;
    if ((D_84193DD0[9] & 7) == 2) func_8410B578(10.0f);
    if ((D_84193DD0[9] & 7) == 0) func_8410B578(15.0f);
    if ((D_84193DD0[9] & 7) == 3) func_8410B578(20.0f);
    if ((D_84193DD0[9] & 7) == 4) func_8410B578(25.0f);
}

void func_84117948(ActivePokemon *arg0) {
    s32 temp_v0;

    if ((*(u16 *)((u8 *)(D_84193DD0) + (4))) == 0xE) {
        func_84112158(arg0, 0xFE);
        return;
    }
    temp_v0 = (*(u8 *)((u8 *)(D_84193DD0) + (9))) & 7;
    if ((temp_v0 != 6) && ((arg0->unk_618) != 0xD4) && (temp_v0 != 2) && (temp_v0 != 5)) {
        func_84112158(arg0, 0xFE);
    }
}

void func_841179C4(ActivePokemon *arg0) {
    extern void func_84111D64(ActivePokemon *, s32);
    s32 temp_v0;

    temp_v0 = D_84193DD0[9] & 7;
    if ((temp_v0 != 6) && (temp_v0 != 2) && (temp_v0 != 5)) {
        func_84111D64(arg0,
            *(u8 *)((u8 *)arg0->animationRecords + 0x13D8));
        func_84111DB4(arg0, 0);
    }
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84120BB4(S1_unk_D_86002F34_00C *, ActivePokemon *);
void func_84117A24(ActivePokemon *arg0) {

    if (((arg0->unk_619 + 2) == arg0->unk_7E8) &&
        (arg0->unk_618 == 0xC7)) {
        func_84120BB4(D_841911E0->camera, arg0);
        func_8410C934(D_841911E0->camera, arg0,
            D_841911E0->unk_98);
        func_84111348(arg0, 0x19);
    }
}

extern void func_80023A3C(s32, s32, s32);
extern void func_80024480(s32, s32);
extern void func_800231A0(int, u32, s32, ...);
extern u8 * D_84193DD0;
void BattleAnim_DispatchActionFeedback(ActivePokemon *arg0) {
    s32 selection;
    selection = arg0->unk_618;
    if (arg0->unk_618 == 48) {
        if ((D_84193DD0[9] & 7) != 5) {
            func_80023A3C(8, 0, 0);
        }
        func_800231A0(arg0->unk_618, arg0->unk_658, 1);
    } else if (selection == 217 || selection == 168) {
        if ((D_84193DD0[9] & 0x40) != 0 || (D_84193DD0[9] & 0x20) != 0) {
            func_800231A0(arg0->unk_618, arg0->unk_658, 11);
        } else {
            func_800231A0(arg0->unk_618, arg0->unk_658, 1);
        }
    } else {
        func_800231A0(arg0->unk_618, arg0->unk_658, 1);
        if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] != 32 &&
            (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) == 0) {
            if ((D_84193DD0[9] & 7) == 3 || (D_84193DD0[9] & 7) == 4) func_80024480(arg0->displayObject.modelId, 6);
            else func_80024480(arg0->displayObject.modelId, 5);
        }
    }
}

void func_84117C18(ActivePokemon *arg0)
{
  u8 temp_v0;
  ;
  if (((arg0->unk_618)) == 0xD9)
  {
    if ((((arg0->unk_619)) + 0x39) == ((arg0->unk_7E8)))
    {
      func_84112564(arg0);
    }
  }
  else
    if (((arg0->unk_618)) == 0xCD)
  {
    if ((((arg0->unk_619)) + 0x13) == ((arg0->unk_7E8)))
    {
      func_84112564(arg0);
    }
  }
  else
    if (((arg0->unk_619)) == ((arg0->unk_7E8)))
  {
    func_84112564(arg0);
  }
}

s32 func_84117CAC(ActivePokemon *arg0) {
    if (((arg0->unk_619) == (arg0->unk_7E8)) && (((*(u8 *)((u8 *)(D_84193DD0) + (9))) & 7) != 6)) {
        return 1;
    }
    return 0;
}

extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_84112580(ActivePokemon *arg0);
// PORT: func_84117C18 is declared by the port (merge)
extern s32 func_8411DC80(u16, s32 *, s32);
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
void func_84117CEC(ActivePokemon *arg0) {
    u8 pad[8];
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    func_841139D0(arg0);
    if (func_84117CAC(arg0)) {
        if (func_8411DC80(arg0->unk_618, D_84183A0C, 10) == 0) {
            func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        }
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        BattleAnim_DispatchActionFeedback(arg0);
    }
    func_84117880(arg0);
    func_84117C18(arg0);
    func_84117A24(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        func_841206D0(arg0);
        func_8411FEE8(0);
    }
}

extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112580(ActivePokemon *arg0);
// PORT: func_84117C18 is declared by the port (merge)
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
void func_84117DC4(ActivePokemon *arg0) {
    u8 pad[8];
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (ModelAnim_IsFinished((void *)arg0)) {
        func_84112158(arg0, 0x106);
    }
    if (func_84117CAC(arg0)) {
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        BattleAnim_DispatchActionFeedback(arg0);
    }
    func_84117880(arg0);
    func_84117C18(arg0);
    func_84117A24(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        func_841206D0(arg0);
        func_8411FEE8(0);
    }
}

extern void func_80023A3C(s32, s32, s32);
extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern s32 func_84111C8C(ActivePokemon *);
extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_84112218(ActivePokemon *, s32, s32);
extern void func_84112580(ActivePokemon *arg0);
// PORT: func_84117C18 is declared by the port (merge)
extern ActivePokemon *func_8411E164();
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateTimedMoveEvents(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (arg0->unk_7E8 == 0) {
        if (*(u16 *)(D_84193DD0 + 4) == 11) {
            if (func_84111C8C(arg0) != 0) {
                if (arg0->displayObject.modelId == 252) {
                    if ((D_84193DD0[9] & 7) != 2) func_841179C4(arg0);
                } else {
                    if ((D_84193DD0[9] & 7) != 2) func_8411200C(arg0);
                }
            } else {
                func_84112324(arg0);
                func_841179C4(arg0);
            }
        } else {
            func_84117948(arg0);
        }
    }
    func_841176E0(arg0);
    if (func_84117CAC(arg0) != 0) {
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        switch (*(u16 *)(D_84193DD0 + 4)) {
        case 16: func_80023A3C(17, 0, 0); break;
        case 20: func_80023A3C(18, 0, 0); break;
        default: BattleAnim_DispatchActionFeedback(arg0); break;
        }
    }
    func_84117C18(arg0);
    func_84117A24(arg0);
    func_84117880(arg0);
    if (arg0->unk_7E8 >= arg0->unk_619 + 20 && arg0->unk_618 == 205) {
        if (arg0->unk_658 == 16 || arg0->unk_658 == 17 || arg0->unk_658 == 18) {
            func_84112218(arg0, 254, 1);
        } else if (arg0->displayObject.modelId == 101) {
            func_84111D64(arg0, 8);
        } else {
            func_84112218(arg0, 251, 1);
        }
    }
    if (arg0->unk_7E8 >= arg0->unk_619) {
        BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) func_84112580(arg0);
    if (ModelAnim_IsFinished(arg0) != 0) {
        func_84111D64(arg0, (arg0->animationRecords)[5020]);
        if (*(u16 *)(D_84193DD0 + 4) == 11) func_84112324(arg0);
    }
    func_84117648(arg0);
}

extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108E00(ActivePokemon *, s32);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern s32 func_8411DC80(u16, s32 *, s32);
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
extern u8 * D_84193DD0;
void func_84118138(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (arg0->unk_7E8 == 0) {
        func_84112158(arg0, 0xFE);
    }
    if (func_84117CAC(arg0) != 0) {
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        func_80023A3C(9, 0, 0);
        arg0->unk_7F4 |= 0x20;
    }
    func_84117880(arg0);
    func_84117C18(arg0);
    func_841176E0(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    if (func_8411DC80(arg0->displayObject.modelId, D_84183A50, 10)) {
        if ((arg0->displayObject.unk_040.unk_08 >> 16) == 0) func_84112464(arg0);
    } else if ((arg0->displayObject.unk_040.unk_08 >> 16) == 6) func_84112464(arg0);
    if (arg0->unk_7E8 == 8) func_8410890C(0xFE, arg0);
    if (arg0->unk_7E8 == 9) {
        s32 i = func_8411E1F8(arg0);
        if ((*(u16 *)((u8 *)D_84193DD0 + (i << 4) + 0x12) & 2) ||
            ((i = func_8411E1F8(arg0)), (*(u16 *)((u8 *)D_84193DD0 + (i << 4) + 0x12) & 4))) func_84108E00(arg0, 1);
    }
    func_841139D0(arg0);
    func_84117648(arg0);
}

extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108E00(ActivePokemon *, s32);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern s32 func_8411DC80(u16, s32 *, s32);
extern u8 * D_84193DD0;
void func_841182E0(ActivePokemon *a){s32 i;if(a->unk_7E8==0)func_84112158(a,0xFE);if(func_84117CAC(a)){BattleAnim_DispatchActionFeedback(a);func_80023A3C(9,0,0);a->unk_7F4|=0x20;}func_84117C18(a);if(a->unk_619+10==a->unk_7E8)func_84112580(a);if(func_8411DC80(a->displayObject.modelId,D_84183A50,10)){if((a->displayObject.unk_040.unk_08>>16)==0)func_84112464(a);}else if((a->displayObject.unk_040.unk_08>>16)==6)func_84112464(a);if(a->unk_7E8==8)func_8410890C(0xFE,a);if(a->unk_7E8==9){i=func_8411E1F8(a);if((*(u16*)((u8*)D_84193DD0+(i<<4)+0x12)&2)||(i=func_8411E1F8(a),(*(u16*)((u8*)D_84193DD0+(i<<4)+0x12)&4)))func_84108E00(a,1);}func_841139D0(a);func_84117648(a);}

extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_84112580(ActivePokemon *arg0);
// PORT: func_84117C18 is declared by the port (merge)
extern ActivePokemon *func_8411E164();
void func_8411845C(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (func_84117CAC(arg0)) {
        func_84117880(arg0);
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        if (arg0->unk_618 != 0xCD) {
            BattleAnim_InitMovementByType(arg0, arg0->unk_61F);
        }
    }
    func_84117880(arg0);
    func_84117A24(arg0);
    func_84117C18(arg0);
    if ((arg0->unk_618 != 0xCD) && (arg0->unk_7E8 >= arg0->unk_619)) {
        BattleAnim_UpdateMovementByType(arg0, arg0->unk_61F);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    func_841176E0(arg0);
    func_84117648(arg0);
}

extern void func_841087B8(s32, ActivePokemon *, ActivePokemon *);
extern void func_84108A10(ActivePokemon *);
extern void func_84111D64(ActivePokemon *, s32);
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
void func_8411854C(ActivePokemon *arg0) {
    if (func_84117CAC(arg0) != 0) {
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        BattleAnim_DispatchActionFeedback(arg0);
        arg0->unk_7F4 &= 0xFFFD;
        func_8003EF70(arg0);
        arg0->displayObject.unk_000.unk_02 |= 0x20;
        func_84108A10(arg0);
        arg0->unk_7F4 &= 0xFFDF;
    }
    func_84117880(arg0);
    func_84117C18(arg0);
    func_841176E0(arg0);
    if (ModelAnim_IsFinished(arg0) != 0) {
        func_84111D64(arg0, (arg0->animationRecords)[0x139C]);
    }
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    func_84117648(arg0);
}

extern void func_841087B8(s32 arg0, ActivePokemon *arg1, ActivePokemon *arg2);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
void func_8411862C(ActivePokemon *arg0) {
    BattleAnim_UpdateMoveFramesAndCamera(arg0);
    if (func_84117CAC(arg0) != 0) {
        func_841087B8(arg0->unk_618, func_8411E164(arg0), arg0);
        func_84112158(arg0, 0x105);
        func_8410890C(0x100, arg0);
        func_80023A3C(0xC, arg0->displayObject.modelId, 0);
        BattleAnim_DispatchActionFeedback(arg0);
        arg0->unk_7F4 |= 0x40;
    }
    func_84117880(arg0);
    func_84117C18(arg0);
    func_84112418(arg0);
    func_841176E0(arg0);
    if (arg0->unk_619 + 10 == arg0->unk_7E8) {
        func_84112580(arg0);
    }
    func_84113920(arg0);
    func_84117648(arg0);
}

void func_84118704(ActivePokemon *arg0) {
    extern void func_84117648(ActivePokemon *);

    if (arg0->unk_7E8 == 0) {
        func_84112564(arg0);
        func_841139D0(arg0);
    }
    func_841139D0(arg0);
    func_84117648(arg0);
}


void func_84118754(ActivePokemon *arg0) {
    if ((arg0->unk_7E8) == 0) {
        func_84112564(arg0);
        func_841139D0(arg0);
    }
    func_84117648(arg0);
}

void func_84118794(ActivePokemon *arg0) {
    if ((arg0->unk_7E8) == 0) {
        func_84112564(arg0);
        func_841139D0(arg0);
    }
    func_84112418(arg0);
    func_84117648(arg0);
}

extern s32 func_841133EC(ActivePokemon *arg0);
extern u8 * D_84193DD0;
void BattleAnim_DispatchAnimationStart(ActivePokemon *arg0) {
    if (func_841133EC(arg0) == 0 && arg0->unk_7F6 == 0) {
        switch (*(u16 *)(D_84193DD0 + 4)) {
        case 17: func_84118704(arg0); break;
        case 13: func_8411845C(arg0); break;
        case 14: func_84118138(arg0); break;
        case 18: func_84118754(arg0); break;
        case 12: func_8411862C(arg0); break;
        case 19: func_84118794(arg0); break;
        case 15:
        case 21: func_8411854C(arg0); break;
        case 59: func_841182E0(arg0); break;
        case 10:
            if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) {
                func_84117CEC(arg0);
            } else if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 2) {
                func_84117DC4(arg0);
            } else {
                BattleAnim_UpdateTimedMoveEvents(arg0);
            }
            break;
        case 75:
        default: BattleAnim_UpdateTimedMoveEvents(arg0); break;
        }
    }
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_064(ActivePokemon *arg0) {
    extern void func_8410B104(void);
    func_8410B104();
    func_84111C44();
    func_8411FEE8(0x50);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84103694(SceneBackgroundRequest *, s16);
extern void func_84113560(s32 arg0);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_DispatchCategoryRecord(ActivePokemon *arg0) {
    func_8411FEE8(80);
    if (arg0->unk_7E8 < 2) return;
    arg0->unk_7F6 = 2;
    switch (*(u16 *)((u8 *)D_84193DD0 + 4)) {
        case 65: func_84113560(252); break;
        case 78: func_84113560(272); break;
        case 79: func_84113560(273); break;
        case 66: func_84113560(253); break;
        case 76: func_84113560(255); break;
        case 6: func_84113560(264); break;
        case 70: func_84113560(267); break;
        case 64: func_84113560(266); break;
        case 67: func_84113560(265); break;
        case 73: func_84113560(271); break;
        case 87: func_84113560(296); break;
        case 74: func_84113560(269); break;
        case 77: func_84113560(270); break;
        case 80: func_84113560(280); break;
        case 81: func_84113560(279); break;
        case 82: func_84113560(277); break;
        case 83: func_84113560(278); break;
        case 84: func_84113560(276); break;
        case 85: func_84113560(291); break;
        case 72: func_84113560(293); break;
        case 86: func_84113560(295); break;
        case 88: func_84113560(297); break;
        case 89: func_84103694(&D_84193DD8, 195); break;
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *arg0, u16 arg1);
extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_RefreshCategoryCamera(ActivePokemon *arg0) {
    s16 previous;
    BattleCameraController *camera;
    if (arg0->unk_7F6 == 1) return;
    if (func_84113430(arg0) == 0) return;
    func_84112EAC(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(80);
    func_841126C8(arg0);
    func_84111C1C();
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 6:
    case 60:
    case 61:
    case 73:
    case 85:
    case 87:
    case 88:
    case 89:
        D_841911E0->unk_98 = 0;
        func_84113D38(arg0);
        break;
    case 79:
        if (D_84193DD0[8] == 174) func_80030420((u8)func_8411E1F8(arg0), D_84193DD0[8], arg0->displayObject.modelId, 1);
        /* fall through */
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
    case 72:
    case 74:
    case 76:
    case 77:
    case 78:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 86:
        func_84113D38(arg0);
        camera = D_841911E0;
        previous = camera->unk_98;
        do {
            BattleAnim_SelectCameraPreset(camera, 40);
            camera = D_841911E0;
        } while (previous == camera->unk_98);
        break;
    case 71:
    case 75:
    default:
        break;
    }
    if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] == 32) func_84112464(arg0);
    else if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) func_84112324(arg0);
    func_84111348(arg0, 0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void BattleAnim_InitMovementByType(ActivePokemon *, s32);
extern void func_80023A3C(s32, s32, s32);
extern void func_80024180(u32 arg0, s32 arg1);
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84112564(ActivePokemon *arg0);
extern void func_84112580(ActivePokemon *arg0);
extern s32 func_841133EC(ActivePokemon *arg0);
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
extern u8 * D_84193DD0;
void BattleAnim_UpdateCategoryActionTimeline(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 1) return;
    if (func_841133EC(arg0) != 0) return;
    if (arg0->unk_7E8 == 2) {
        func_84112564(arg0);
        func_84112580(arg0);
        switch (*(u16 *)(D_84193DD0 + 4)) {
        case 69:
            if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) == 0) {
                func_8410890C(261, arg0);
                func_80023A3C(30, 0, 0);
                BattleAnim_InitMovementByType(arg0, 16);
            }
            break;
        case 72:
            func_8410890C(293, arg0);
            func_80023A3C(21, 0, 0);
            break;
        case 60:
        case 61:
        case 68:
            func_8410890C(257, arg0);
            func_80023A3C(11, 0, 0);
            break;
        case 62:
            func_8410890C(258, arg0);
            func_80023A3C(13, 0, 0);
            break;
        case 63:
            func_8410890C(259, arg0);
            func_80023A3C(14, 0, 0);
            break;
        case 65:
            func_80023A3C(15, 0, 0);
            func_8410890C(252, arg0);
            break;
        case 78:
            func_80023A3C(31, 0, 0);
            func_8410890C(272, arg0);
            break;
        case 66:
            func_80023A3C(16, 0, 0);
            func_8410890C(253, arg0);
            break;
        case 76:
            func_8410890C(255, arg0);
            func_80023A3C(34, 0, 0);
            break;
        case 6:
            func_8410890C(264, arg0);
            func_80023A3C(24, 0, 0);
            break;
        case 70:
            func_8410890C(267, arg0);
            func_80023A3C(22, 0, 0);
            break;
        case 64:
            func_8410890C(266, arg0);
            func_80023A3C(20, 0, 0);
            break;
        case 67:
            func_8410890C(265, arg0);
            func_80023A3C(19, 0, 0);
            break;
        case 73:
            func_80023A3C(25, 0, 0);
            func_8410890C(271, arg0);
            break;
        case 74:
            func_8410890C(269, arg0);
            func_80023A3C(29, 0, 0);
            break;
        case 87:
            func_80023A3C(46, 0, 0);
            func_8410890C(296, arg0);
            break;
        case 77:
            func_8410890C(270, arg0);
            func_80023A3C(29, 0, 0);
            break;
        case 79:
            func_80023A3C(15, 0, 0);
            func_8410890C(273, arg0);
            break;
        case 80:
            func_8410890C(280, arg0);
            func_80023A3C(35, 0, 0);
            break;
        case 81:
            func_8410890C(279, arg0);
            func_80023A3C(33, 0, 0);
            break;
        case 82:
            func_8410890C(277, arg0);
            func_80023A3C(33, 0, 0);
            break;
        case 83:
            func_8410890C(278, arg0);
            func_80023A3C(33, 0, 0);
            break;
        case 84:
            func_8410890C(276, arg0);
            func_80023A3C(33, 0, 0);
            break;
        case 85:
            func_8410890C(291, arg0);
            func_80023A3C(37, 0, 0);
            break;
        case 86:
            func_8410890C(269, arg0);
            func_80023A3C(295, 0, 0);
            break;
        case 88:
            func_8410890C(297, arg0);
            func_80023A3C(36, 0, 0);
            break;
        case 89:
            func_84108728(195, arg0, func_8411E164(arg0));
            func_80023A3C(47, 0, 0);
            break;
        }
    }
    if (*(u16 *)(D_84193DD0 + 4) == 69 && arg0->unk_7E8 >= 2) BattleAnim_UpdateMovementByType(arg0, 16);
    func_84113D38(arg0);
    if ((((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][0] & 7) != 0) func_84112418(arg0);
    if (arg0->unk_7E8 == 71) {
        func_84111C1C();
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        func_841206D0(arg0);
        func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
        if (*(u16 *)(D_84193DD0 + 4) == 69) func_80024180(30, 0);
        if (*(u16 *)(D_84193DD0 + 4) == 80) func_80024180(35, 0);
    }
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_197(ActivePokemon *arg0) {
    func_84111C44();
    func_8411FEE8(0x50);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84103694(SceneBackgroundRequest *, s16);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84113560(s32 arg0);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_DispatchDelayedCategory(ActivePokemon *arg0) {
    if (arg0->unk_7E8 < 2) return;
    arg0->unk_7F6 = 2;
    func_8411FEE8(80);
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 49: func_84113560(262); break;
    case 52: func_84113560(289); break;
    case 50: func_84113560(263); break;
    case 53: func_84113560(287); break;
    case 54: func_84113560(268); break;
    case 48: func_84103694(&D_84193DD8, 275); break;
    case 51: func_84113560(288); break;
    }
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
        func_84113D38((u8 *)D_84191208);
        func_84113D38((u8 *)D_8419120C);
        if (D_841911E0->unk_98 != 33) {
            func_84111348(arg0, 29);
        }
        break;
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_199(ActivePokemon *arg0) {
    if (arg0->unk_7F6 != 1) {
        if (func_84113430(arg0) != 0) {
            arg0->unk_7E8 = 0;
            func_8411FEE8(0x64);
            if (*(u16 *)(D_84193DD0 + 4) == 0x36) {
                func_84112EAC(arg0);
                func_84113D38(arg0);
                D_841911E0->unk_98 = 0;
                func_84111348(arg0, 0);
                BattleAnim_InitMovementByType(arg0, 0x17);
            }
arg0->callbacks[D_841911F4] = D_84183D50;
        }
    }
}

/* mkdraft:func_84119630 begin */
extern u8 *D_84193DD0;
extern s32 func_841133EC(ActivePokemon *);
extern void func_84112564(ActivePokemon *);
extern void func_84112580(ActivePokemon *);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_80023A3C(s32, s32, s32);
extern void BattleAnim_UpdateMovementByType(ActivePokemon *, s32);
extern void func_841206D0(ActivePokemon *);
extern void func_8411FEE8(s32);
extern void func_80024180(u32, s32);

void func_84119630(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 1) {
        return;
    }
    if (func_841133EC(arg0) != 0) {
        return;
    }
    if (arg0->unk_7E8 == 2) {
        func_84112564(arg0);
        func_84112580(arg0);
        switch (*(u16 *)(D_84193DD0 + 4)) {
            case 0x31:
                func_8410890C(0x106, arg0);
                func_80023A3C(0x1A, 0, 0);
                break;
            case 0x34:
                func_8410890C(0x121, arg0);
                func_80023A3C(0x1A, 0, 0);
                break;
            case 0x32:
                func_8410890C(0x107, arg0);
                func_80023A3C(0x1B, 0, 0);
                break;
            case 0x35:
                func_8410890C(0x11F, arg0);
                func_80023A3C(0x29, 0, 0);
                break;
            case 0x30:
                func_8410890C(0x113, arg0);
                func_80023A3C(0x1C, 0, 0);
                break;
            case 0x33:
                func_8410890C(0x120, arg0);
                func_80023A3C(0x2A, 0, 0);
                break;
            case 0x36:
                func_80023A3C(0x17, 0, 0);
                func_8410890C(0x10C, arg0);
                break;
        }
    }
    if (*(u16 *)(D_84193DD0 + 4) == 0x36) {
        BattleAnim_UpdateMovementByType(arg0, 0x17);
    }
    switch (*(u16 *)(D_84193DD0 + 4)) {
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
            BattleAnim_Dispatch_002((u8 *)D_84191208);
            BattleAnim_Dispatch_002((u8 *)D_8419120C);
            break;
        case 0x36:
            BattleAnim_Dispatch_002(arg0);
            break;
    }
    if (arg0->unk_7E8 == 0x33) {
        if (*(u16 *)(D_84193DD0 + 4) == 0x36) {
            func_84111C1C();
        }
        arg0->unk_7F4 &= ~1;
        arg0->unk_7F4 &= ~2;
        func_841206D0(arg0);
        func_8411FEE8(0);
        switch (*(u16 *)(D_84193DD0 + 4)) {
            case 0x31:
            case 0x34:
                func_80024180(0x1A, 0);
                break;
            case 0x32:
            case 0x35:
                func_80024180(0x1B, 0);
                break;
            case 0x30:
            case 0x33:
                func_80024180(0x1C, 0);
                break;
        }
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}
/* mkdraft:func_84119630 end */

#ifdef CC_CHECK
#define CALL_FUNC_84111C8C(x) ((s32 (*)(u8 *))func_84111C8C)(x)
#else
#define CALL_FUNC_84111C8C(x) func_84111C8C(x)
#endif
void func_84119908(ActivePokemon *arg0) {
#ifndef CC_CHECK
    extern s32 func_84111C8C();
#endif
    struct {
        u8 *saved;
        s32 unused;
    } local;
    u8 *table;
    s32 index;

    table = arg0->displayObject.unk_000.unk_0C;
    local.saved = (u8 *)Port_ModelAnimationBank(table, 0); // PORT: was a call through the asset's N64 +0x2C getter
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_84111C44();
    func_841126C8(arg0);
    func_8411FEE8(0x258);
    index = func_8411E1F8(arg0);

    if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) {
        func_841139D0(arg0);
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
        func_84108CE8(arg0);
        arg0->unk_7F4 &= ~1;
        func_8003EF70(arg0);
        arg0->unk_7F4 &= ~0x40;
        arg0->unk_7F6 = 4;
        func_84112564(arg0);
        func_84112580(arg0);
    } else {
        func_84111348(arg0, 7);
        func_84112158(arg0, 0xFB);
        if (CALL_FUNC_84111C8C(arg0)) {
            func_841120AC(arg0, 0x105, 0x14);
        } else {
            func_84111E50(arg0, (arg0->animationRecords)[0x152D]);
            if (*(s8 *)(arg0->animationRecords + 0x152D) < 0 || local.saved[5] <= 0) {
                func_841120AC(arg0, 0x105, 0x14);
            } else {
                func_841120AC(arg0, 0xFB, arg0->displayObject.unk_054.unk_04->unk_0A + 0x36);
            }
        }
        func_84112324(arg0);
    }
arg0->callbacks[D_841911F4] = D_84183D50;
}
#undef CALL_FUNC_84111C8C

extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_84112580(ActivePokemon *arg0);
extern s32 func_84111C8C(ActivePokemon *);
void BattleAnim_UpdateModelEventSequence(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 0:
        if (arg0->unk_7E8 == 20) {
            arg0->unk_7F4 &= ~1;
            func_8003EF70(arg0);
            arg0->unk_7F4 &= ~0x40;
            func_84108CE8(arg0);
            if (func_84111C8C(arg0)) {
                func_84111D64(arg0, (arg0->animationRecords)[5420]);
                func_84111DB4(arg0, 0);
                arg0->unk_7F6 = 1;
            } else {
                func_84111E50(arg0, (arg0->animationRecords)[5421]);
                func_84111E80(arg0, 0);
                arg0->unk_7F6 = 1;
            }
        }
        break;
    case 1:
        if (func_84111C8C(arg0)) {
            if (ModelAnim_IsFinished(arg0)) {
                func_84111D64(arg0, (arg0->animationRecords)[5020]);
                func_84111DB4(arg0, 0);
                arg0->unk_7E8 = 0;
                arg0->unk_7F6 = 2;
                func_84112564(arg0);
                func_84112580(arg0);
            }
        } else {
            if (func_84111FA4(arg0)) {
                func_84111E50(arg0, (arg0->animationRecords)[5021]);
                func_84111E80(arg0, 0);
                arg0->unk_7E8 = 0;
                arg0->unk_7F6 = 2;
                func_84112564(arg0);
                func_84112580(arg0);
            }
        }
        break;
    case 2:
        if (arg0->unk_7E8 == 30) {
            func_84111BEC(arg0);
            arg0->unk_7F6 = 3;
        }
        break;
    case 4:
        func_841139D0(arg0);
        if (arg0->unk_7E8 == 60) {
            func_84111BEC(arg0);
            arg0->unk_7F6 = 5;
        }
        break;
    }
}

extern void func_8410B104();
void BattleAnim_Dispatch_120(ActivePokemon *arg0) {
    func_8411FEE8(0x3E);
    func_84111C44();
    func_8410B104();
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_84112580(ActivePokemon *arg0);
extern void func_84112E40(ActivePokemon *arg0);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_InitializeCategorySequence(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) return;
    func_841126C8(arg0);
    func_84112E40(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(62);
    arg0->unk_61A = 60;
    D_841911E0->unk_98 = 0;
    func_84111348(arg0, 0);
    arg0->unk_61F = 255;
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 44:
        arg0->unk_7F6 = 0;
        if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 4) {
            func_841139D0(arg0);
        } else {
            func_84112464(arg0);
        }
        break;
    case 2:
        arg0->unk_7F6 = 0;
        func_84112464(arg0);
        break;
    case 3:
    case 5:
        func_84113D38(arg0);
        break;
    case 4:
        func_84112324(arg0);
        break;
    case 7:
        func_84112158(arg0, 251);
        if (((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][1] & 2) {
            D_841911E0->unk_98 = 37;
        } else {
            D_841911E0->unk_98 = 36;
        }
        arg0->unk_61A = 35;
        func_8411FEE8(37);
        func_84113D38(arg0);
        break;
    case 8:
        arg0->unk_61A = 35;
        D_841911E0->unk_98 = 36;
        func_84112324(arg0);
        func_8411FEE8(37);
        break;
    case 9:
        D_841911E0->unk_98 = 38;
        arg0->unk_61A = 35;
        func_84112464(arg0);
        func_8411FEE8(37);
        break;
    }
    func_84112564(arg0);
    func_84112580(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

/* mkdraft:func_84119F24 begin */
void func_84119F24(ActivePokemon *arg0) {
    s16 val;
    s32 index;

    if (func_841133EC(arg0) != 0) {
        return;
    }
    switch (*(u16 *)(D_84193DD0 + 4)) {
        case 0x2C:
            index = func_8411E1F8(arg0);
            if (*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12) & 4) {
                func_841139D0(arg0);
                arg0->unk_7F4 &= ~2;
                func_84112290(arg0);
                func_84108CE8(arg0);
                arg0->unk_7F4 &= ~0x20;
            } else {
                switch (arg0->unk_7F6) {
                    case 0:
                        if (arg0->unk_7E8 == 0x23) {
                            arg0->unk_7F6 = 1;
                            arg0->unk_7F4 &= ~2;
                            func_8003EF70(arg0);
                            arg0->displayObject.unk_000.unk_02 |= 0x20;
                            func_84108CE8(arg0);
                            arg0->unk_7F4 &= ~0x20;
                        }
                        break;
                    case 1:
                        val = (arg0->displayObject.unk_040.unk_08 >> 16) - 1;
                        if (val < 0) {
                            arg0->unk_7F6 = 2;
                            func_84112158(arg0, 0xFB);
                        }
                        func_84111E80(arg0, val);
                        func_84111DB4(arg0, val);
                        break;
                }
            }
            break;
        case 3:
        case 5:
            BattleAnim_Dispatch_002(arg0);
            break;
        case 7:
            if (arg0->unk_7E8 >= 0x23) {
                func_8411EF08((u8 *)func_8411E164(arg0));
            }
            BattleAnim_Dispatch_002(arg0);
            break;
        case 4:
        case 8:
            func_84112418(arg0);
            break;
    }
    if (arg0->unk_61A == arg0->unk_7E8) {
        func_84111BEC(arg0);
        arg0->unk_7F4 &= ~1;
        arg0->unk_7F4 &= ~2;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}
/* mkdraft:func_84119F24 end */

extern void func_84112E40(ActivePokemon *);
void BattleAnim_Dispatch_141(ActivePokemon *arg0) {
    func_8411FEE8(0x1F);
    func_84112E40(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_142(ActivePokemon *arg0) {
    s32 index;

    if (func_84113430(arg0) != 0) {
        func_841126C8(arg0);
        arg0->unk_7E8 = 0;
        func_8411FEE8(0x1F);
        index = func_8411E1F8(arg0);
        if (((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x12)) & 2) != 0) {
            D_841911E0->unk_98 = 0x24;
        } else {
            D_841911E0->unk_98 = 0;
        }
        func_84111348(arg0, 0);
        func_84113D38(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_8410890C(s32, ActivePokemon *);
void BattleAnim_Dispatch_143(ActivePokemon *arg0) {
    if (func_841133EC(arg0) != 0) return;

    BattleAnim_Dispatch_002((u8 *)arg0);
    if (arg0->unk_7E8 == 2) {
        func_84112564(arg0);
        func_8410890C(0x104, arg0);
        func_80023A3C(8, 0, 0);
    }
    if (arg0->unk_7E8 == 0x1E) {
        arg0->unk_7F4 &= 0xFFFE;
        arg0->unk_7F4 &= 0xFFFD;
        func_841206D0((u8 *)arg0);
        arg0->unk_7E8 = 0;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

void func_8411A310(ActivePokemon *arg0) {
    u8 *temp_v0;
    u8 *temp_v1;
    s32 temp_a3;
    temp_v0 = arg0->displayObject.unk_000.unk_0C;
    temp_v1 = (u8 *)Port_ModelAnimationBank(temp_v0, 0); // PORT: was a call through the asset's N64 +0x2C getter
    if (arg0->unk_7E8 >= arg0->unk_61A) {
        func_84111E50(arg0, *(s8 *)(arg0->animationRecords + 0x13C5));
        if (*(s8 *)(arg0->animationRecords + 0x13C5) >= 0) {
            if (temp_v1[5] > 0) { // the bank's eventCount (+5 on both)
                temp_a3 = Port_ModelAnimEndFrame(arg0->displayObject.unk_054.unk_04) - 1; // PORT: the event header's end frame (raw BE data; N64 +0xA)
                if (temp_a3 < arg0->unk_61A) {
                    func_84111E80(arg0, temp_a3);
                } else {
                    func_84111E80(arg0, arg0->unk_61A);
                }
            }
        }
    }
}

void func_8411A3D4(ActivePokemon *arg0) {
    extern u8 D_84183C74;
    extern u32 func_8003570C(void);
    void *temp_v1;

    if ((arg0->unk_7EC & 1) == 0) {
        // The fainting selector is a raw byte table, unlike the neighboring
        // lifted u16 selector arrays (17 must remain 17, not 0x1100).
        D_841911E0->unk_98 = Port_ReadBE16((u8 *)&D_84183C74 + (func_8003570C() % 3) * 2);
        temp_v1 = arg0->animationRecords;
        arg0->unk_619 = *(u8 *)((u8 *)temp_v1 + 0x13CF);
        arg0->unk_61A = *(u8 *)((u8 *)temp_v1 + 0x13CE);
        arg0->unk_620 = *(u8 *)((u8 *)temp_v1 + 0x13CD);
    }
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_036(ActivePokemon *arg0) {
    extern void func_84108A10(ActivePokemon *);

    func_8411FEE8(0x258);
    func_84111C44();
    func_84108A10(arg0);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 3;
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84113560(s32);
extern s32 func_8411DC80(u16, s32 *, s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_037(ActivePokemon *arg0) {
    if (arg0->unk_7E8 >= 2) {
        arg0->unk_7F6 = 5;
        func_8411FEE8(0x258);
        if (func_8411DC80(arg0->displayObject.modelId, (s32 *)&D_84183A5C, 0x32)) {
            func_84113560(0x11A);
            arg0->unk_7E8 = 0;
        } else {
            func_84113560(0x11A);
            arg0->unk_7E8 = 0;
        }
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_80024480(s32, s32);
extern void func_84108A10(ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_8411FEE8(s32);
void func_8411A544(ActivePokemon *arg0) {
    if (arg0->unk_7F6 == 3) return;
    if (func_84113430(arg0) == 0) return;
    func_841126C8(arg0);
    arg0->unk_7F4 = 0;
    func_84112290(arg0);
    func_84108A10(arg0);
    func_80024480(arg0->unk_658, 1);
    func_8411A3D4(arg0);
    arg0->unk_7E8 = 0;
    func_8411FEE8(0x258);
    if (D_841911E0->unk_98 != 0x21) func_84111348(arg0, 0xB);
    arg0->unk_7EA = 0;
    func_84112158(arg0, 0xFD);
    arg0->unk_7F6 = 0;
    func_84112564(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

u8 func_8411E244(ActivePokemon *, M2C_UNK);                   /* extern */

void func_8411A620(ActivePokemon *arg0) {
    if ((arg0->unk_7F6 != 3) && (func_841133EC(arg0) == 0)) {
        if (arg0->unk_7F6 == 0) {
            if (arg0->unk_619 == arg0->unk_7E8) {
                if (func_8411E244(arg0, 0x119) != 0xFF) {
                    func_8410890C(0x119, arg0);
                    func_80023A3C(7, (s32) arg0->displayObject.modelId, 0);
                }
                func_84112580(arg0);
            }
            if (arg0->unk_61A == arg0->unk_7E8) {
                func_80023A3C(6, 0, 0);
                func_8410890C(0x11A, arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 2;
            }
        }
        if ((arg0->unk_7EC & 1) && ((arg0->unk_61A + 0x19) == arg0->unk_7E8)) {
            func_8411EE74(arg0);
        }
        func_8411A310(arg0);
    }
}

void BattleAnim_Dispatch_225(ActivePokemon *arg0) {
    func_8411FEE8(0x50);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_8411EE74();
void BattleAnim_Dispatch_226(ActivePokemon *arg0) {
    s32 temp_v0;

    temp_v0 = *(u16 *)((u8 *)D_84193DD0 + 6);
    if (temp_v0 == 0x4D) {
        func_84112580(arg0);
        func_84112564(arg0);
        temp_v0 = *(u16 *)((u8 *)D_84193DD0 + 6);
    }
    if (temp_v0 == 0x37) {
        func_8411EE74(arg0);
    }
    func_8411A310(arg0);
}

extern void func_8411FEE8(s32);
extern s32 func_8006456C(s32);
extern u8 *D_84193DD0;
void BattleAnim_ResetPackedModelState(ActivePokemon *arg0) {
    s32 variant;
    struct {
        u16 format_input;
        u8 side;
    } model;
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(300);
    model.side = func_8411E1F8(arg0);
    model.format_input = ((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2];
    variant = Port_BattleShiny(model.side, func_8006456C(model.format_input)); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, arg0->unk_65C,
        *(Func80041FA0State *)(((u8 (*)[16])(D_84193DD0 + 16))[model.side] + 8), variant);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
void BattleAnim_Dispatch_023(ActivePokemon *arg0) {
    // PORT: func_800427B8 is declared in port_types.h
    extern void func_84112EDC(ActivePokemon *);

    if (func_800427B8(arg0->unk_5C0) != 0) {
        func_84112EDC(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

void BattleAnim_Dispatch_024(ActivePokemon *arg0) {
    if (((arg0->unk_7F6) != 0) && ((arg0->unk_7E8) == 4)) {
        func_841206D0(arg0);
        func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern s32 func_8006456C(s32);
extern void func_84108A10(ActivePokemon *);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_8411A964(ActivePokemon *arg0) {
    s32 first;
    s32 second;
    u8 saved;
    s32 result;

    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x12C);
    first = func_8411E1F8(arg0);
    arg0->unk_65C = *(u16 *)((u8 *)D_84193DD0 + (first << 4) + 0xC);
    func_84108A10(arg0);
    saved = (u8)func_8411E1F8(arg0);
    second = func_8411E1F8(arg0);
    result = Port_BattleShiny(second, func_8006456C(*(u16 *)((u8 *)D_84193DD0 + (second << 4) + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)((u8 *)D_84193DD0 + (saved << 4) + 0x18), result);
    func_841126C8(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

// PORT: func_800427B8 is declared in port_types.h
extern void func_8410890C(s32, ActivePokemon *);
void BattleAnim_Dispatch_163(ActivePokemon *arg0) {
    // PORT: func_800427B8 is declared in port_types.h
    extern void func_84112EDC(ActivePokemon *);
    extern void func_8410890C(s32, ActivePokemon *);
    s32 index;

    func_841139D0(func_8411E164(arg0));
    if (func_800427B8(arg0->unk_5C0) != 0) {
        func_84112EDC(arg0);
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 1;
        index = func_8411E1F8(arg0);
        if ((*(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0x10) & 7) != 0) {
            func_8410890C(0x100, arg0);
        }
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_164(ActivePokemon *arg0) {
    if (arg0->unk_7F6 != 0) {
        func_841139D0(func_8411E164(arg0));
        if (arg0->unk_7E8 == 4) {
            func_841206D0(arg0);
            func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
        }
    }
}

extern void func_84113560(s32);
void BattleAnim_Dispatch_127(ActivePokemon *arg0) {
    arg0->unk_618 = 1;
    func_84111C44();
    func_84113560(0x126);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern u32 func_8003570C(void);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108A10(ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84111D64(ActivePokemon *, s32);
extern void func_84112564(ActivePokemon *);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_8411ABAC(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) return;
    func_841126C8(arg0); arg0->unk_7E8 = 0; func_8411FEE8(0x258);
    D_841911E0->unk_98 = *(u16 *)((u8 *)&D_84183C7C + ((func_8003570C() & 3) << 1)); func_84111348(arg0, 0x1B); func_80023A3C(6, 0, 0);
    switch (*(u16 *)((u8 *)D_84193DD0 + 4)) { case 0x20: D_841911E0->unk_98 = 0x11; func_84108A10(arg0); func_84112464(arg0); break; case 0x1E: func_84111D64(arg0, *(u8 *)(arg0->animationRecords + 0x139C)); break; case 0x1F: func_84108A10(arg0); func_84111D64(arg0, *(u8 *)(arg0->animationRecords + 0x139C)); func_84112324(arg0); break; default: break; }
    func_84112564(arg0); func_8410890C(0x126, arg0);arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_129(ActivePokemon *arg0) {
    if (func_841133EC(arg0) == 0) {
        if (arg0->unk_7E8 == 0x46) {
            arg0->unk_7F4 = arg0->unk_7F4 & 0xFFFE;
            arg0->unk_7F4 = arg0->unk_7F4 & 0xFFFD;
            func_841206D0((u8 *)arg0);
            arg0->unk_7E8 = 0;
            func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
        }
    }
}

void BattleAnim_Dispatch_101(ActivePokemon *arg0) {
    s8 temp_v0;

    temp_v0 = (arg0->unk_7F6);
    switch (temp_v0) {                              /* irregular */
    case 1:
        (arg0->unk_7F6) = 2;
        return;
    case 2:
        func_84112158(arg0, 0xFC);
        (arg0->unk_7F6) = 3;
        return;
    case 3:
        if (ModelAnim_IsFinished(arg0) != 0) {
            func_841206D0(arg0);
            func_84112158(arg0, 0xFB);
            func_8411FEE8(0);
        }
        return;
    }
}

extern s32 func_8006456C(s32);
extern u8 * D_84193DD0;
void BattleAnim_Dispatch_099(ActivePokemon *arg0) { s32 first; s32 second; u8 saved; s32 result; first = func_8411E1F8(arg0); arg0->unk_65C = *(u16 *)((u8 *)D_84193DD0 + (first << 4) + 0xC); saved = (u8)func_8411E1F8(arg0); second = func_8411E1F8(arg0); result = Port_BattleShiny(second, func_8006456C(*(u16 *)((u8 *)D_84193DD0 + (second << 4) + 0x14))); func_84112FD0(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)((u8 *)D_84193DD0 + (saved << 4) + 0x18), result); arg0->unk_7F6 = 3; } // PORT: LZ's shiny choice (hue_choice.c)

extern void func_800231A0(int, u32, s32, ...);
// PORT: func_800427B8 is declared in port_types.h
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *func_8411E164();
void func_8411AEA8(ActivePokemon *arg0) {
    u8 *entry;
    if (func_800427B8(arg0->unk_5C0)) {
        func_800231A0(arg0->unk_618, arg0->unk_658, 0);
        func_84108728(arg0->unk_618, arg0, func_8411E164(arg0));
        func_841126C8(arg0);
        func_84112EDC(arg0);
        entry = arg0->unk_618 * 0x14 + arg0->animationRecords;
        arg0->unk_628 = entry[-8];
        arg0->unk_62A = entry[-7];
        arg0->unk_62C = entry[-6];
        arg0->unk_661 = entry[-5];
        arg0->unk_7E8 = 0;
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
        arg0->unk_7F6 = 4;
    }
}

void func_8411AF6C(ActivePokemon *arg0) {
    u8 *entry;
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        D_841911E0->unk_98 = 0;
        index = arg0->unk_618 - 1;
        entry = arg0->animationRecords + (index * 0x14);
        arg0->unk_616 = entry[0];
        arg0->unk_61F = 0xFF;
        arg0->unk_617 = entry[1];
        arg0->unk_619 = entry[0xB];
        arg0->unk_61A = entry[0xA];
        arg0->unk_61B = entry[6];
        arg0->unk_620 = entry[9];
        arg0->unk_61C = entry[2];
        arg0->unk_61D = entry[3];
        arg0->unk_628 = entry[0xC];
        arg0->unk_62A = entry[0xD];
        arg0->unk_62C = entry[0xE];
        arg0->unk_661 = entry[0xF];
    }
}

void BattleAnim_Dispatch_092(ActivePokemon *arg0) {
    func_84111C44();
    (arg0->unk_7F6) = 0;
    (arg0->unk_618) = (u8) (*(u8 *)((u8 *)(D_84193DD0) + (8)));
    func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void func_84111D64(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
void func_8411B070(ActivePokemon *arg0) {
    if (func_84113430(arg0)) {
        arg0->unk_7E8 = 0;
        func_8411AF6C(arg0);
        BattleAnim_SelectCameraPreset(D_841911E0, Port_ReadBE16(D_841849B6 + Port_MoveShow_Camera(arg0->unk_618, 0) * 8)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
        func_84111348(arg0, 0);
        func_84111E50(arg0, arg0->unk_617);
        func_84111D64(arg0, arg0->unk_616);
        func_84111DB4(arg0, arg0->unk_61B);
        func_84111E80(arg0, arg0->unk_61B);
        if (arg0->unk_61A == 0) {
            arg0->unk_7E8 = arg0->unk_61B - 1;
            func_8411FEE8(500);
        } else {
            arg0->unk_7E8 = arg0->unk_61B;
            func_8411FEE8(500);
        }
        arg0->unk_7F6 = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_84111D64(ActivePokemon *, s32);
extern void func_84112564(ActivePokemon *);
void func_8411B160(ActivePokemon *arg0) { if (arg0->unk_619 == arg0->unk_7E8) { arg0->unk_7F6 = 2; if (D_841911E0->unk_98 == 4) D_841911E0->unk_88 = 60.0f; func_84112564(arg0); } if (ModelAnim_IsFinished(arg0) != 0) { func_84111E50(arg0, (arg0->animationRecords)[0x139D]); func_84111D64(arg0, (arg0->animationRecords)[0x139C]); } }

extern void BattleAnim_Dispatch_099(ActivePokemon *);
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
void func_8411B1F4(ActivePokemon *arg0) {
    s8 status;
    status = arg0->unk_7F6;
    switch (status) {
    case 1:
        func_8411B160(arg0);
        break;
    case 2:
        BattleAnim_Dispatch_099(arg0);
        break;
    case 3:
        func_8411AEA8(arg0);
        break;
    case 4:
        if (arg0->unk_7E8 == 0x28) {
            func_841206D0(arg0);
            func_8411FEE8(0);
            arg0->unk_7F6 = 5;
        }
        break;
    }
}

void BattleAnim_Dispatch_078(ActivePokemon *arg0)
{
  int new_var;
  new_var = 0xA4;
  (arg0->unk_7E8) = 0;
  (arg0->unk_7F6) = 0;
  func_8411FEE8(0x64);
  (arg0->unk_618) = new_var;
  func_84111C44();
  func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void BattleAnim_SelectCameraPreset(BattleCameraController *, u16);
extern void func_80030420(s32, s32, u32, s32);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *, s32);
void BattleAnim_Dispatch_079(ActivePokemon *arg0) {
    if (func_84113430(arg0) == 0) {
        return;
    }
    func_841126C8(arg0);
    arg0->unk_7E8 = 0;
    func_84112158(arg0, 0xFB);
    BattleAnim_SelectCameraPreset(D_841911E0,
        Port_ReadBE16(D_841849B6 + Port_MoveShow_Camera(arg0->unk_618, 0) * 8)); // PORT: BE read (raw ROM bytes in the lifted D_841844D0 block; native reads gave 0x2800 for 40)
    func_84111348(arg0, 0);
    arg0->unk_7F6 = 1;
    func_80030420(func_8411E1F8(arg0) & 0xFF,
        arg0->unk_618, arg0->displayObject.modelId, 0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *);
extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_080(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (arg0->unk_7E8 != 30) break;
        arg0->unk_7F6 = 2;
        func_84114600(arg0);
        break;
    case 2:
        arg0->unk_7E8 = 0;
        BattleAnim_LoadSpecialModel(arg0);
        func_8411EFE4(arg0);
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
        arg0->unk_7EA = 0;
        arg0->unk_7F6 = 3;
        func_84112564(arg0);
        break;
    case 3:
        if (arg0->unk_7E8 == 40) {
            func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
        }
        break;
    }
}

extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_148(ActivePokemon *arg0) {
    extern void func_84108AF8(ActivePokemon *);

    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x3E8);
    BattleAnim_LoadSpecialModel(arg0);
    arg0->unk_618 = 0x90;
    func_84111C44();
    func_84108AF8(arg0);
    func_841134A0(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

void BattleAnim_Dispatch_149(ActivePokemon *arg0) {
    func_841139D0(arg0);
    func_84113920(arg0);
    if (func_84113430(arg0) != 0) {
        func_841126C8(arg0);
        func_84112158(arg0, 0xFB);
        (D_841911E0->unk_98) = 0;
        func_84111348(arg0, 0);
        (arg0->unk_7F6) = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_80023A3C(s32, s32, s32);
extern void func_84108728(s32, ActivePokemon *, ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_84112580(ActivePokemon *arg0);
extern void BattleAnim_RefreshSpeciesModel();
extern ActivePokemon *func_8411E164();
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_8411B5A8(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (arg0->unk_7E8 == 30) {
            arg0->unk_7F6 = 2;
            func_84108728(0x90, arg0, func_8411E164(arg0));
            func_80023A3C(0x2D, 0, 0);
        }
        break;
    case 2:
        arg0->unk_7E8 = 0;
        BattleAnim_RefreshSpeciesModel(arg0);
        D_841911E0->unk_98 = 0;
        func_84111348(arg0, 0);
        arg0->unk_7EA = 0;
        arg0->unk_7F6 = 3;
        func_84112564(arg0);
        func_84112580(arg0);
        if (((u16 (*)[8])(D_84193DD0 + 0x10))[func_8411E1F8(arg0)][0] == 0x20) {
            func_84112464(arg0);
        } else if (((u16 (*)[8])(D_84193DD0 + 0x10))[func_8411E1F8(arg0)][0] & 7) {
            func_84112324(arg0);
        }
        break;
    case 3:
        if (arg0->unk_7E8 == 50) {
            func_8411FEE8(0);
            arg0->unk_7F6 = 4;
        }
        break;
    }
    func_84113920(arg0);
}

void func_8411B710(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        index = func_8411E1F8(arg0);
        arg0->unk_65C = *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0xC);
    }
}

extern s32 func_8006456C(s32);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_8411B75C(ActivePokemon *arg0) {
    s32 reservation;
    u8 padding;
    u8 index;
    s32 value;
    func_8411B710((arg0->unk_7F6 = 0, arg0));
    func_8411FEE8(0x12C);
    arg0->unk_7E8 = 0;
    index = func_8411E1F8(arg0);
    value = Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(*(u16 *)(((u8 (*)[0x10])D_84193DD0)[func_8411E1F8(arg0)] + 0x14))); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, arg0->unk_65C, *(Func80041FA0State *)(((u8 (*)[0x10])D_84193DD0)[index] + 0x18), value);
arg0->callbacks[D_841911F4] = D_84183D50;
}

// PORT: func_800427B8 is declared in port_types.h
void BattleAnim_Dispatch_177(ActivePokemon *arg0) {
    if (func_800427B8((arg0->unk_5C0)) != 0) {
        func_841126C8(arg0);
        func_841136E8(arg0);
        func_84112EDC(arg0);
        func_8411FEE8(0x384);
        (arg0->unk_7EA) = 0;
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
        (arg0->displayObject.materialAlpha) = 0;
        func_8410890C(0x12C, arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

void func_8411B898(ActivePokemon *arg0) {
    s8 temp_v0;
    u16 temp_v0_2;
    u16 temp_v0_3;

    temp_v0 = arg0->unk_7F6;
    switch (temp_v0) {                              /* switch 1; irregular */
    case 1:                                         /* switch 1 */
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 2;
        if (D_841911E0->unk_98 != 0x21) {
            arg0->unk_7EA = 0;
            D_841911E0->unk_98 = 0;
            func_84111348(arg0, 0);
            return;
        }
        return;
    case 2:                                         /* switch 1 */
        if (arg0->unk_7E8 == 5) {
            temp_v0_2 = M2C_FIELD(D_84193DD0, u16 *, 4);
            switch (temp_v0_2) {                    /* switch 2; irregular */
            case 45:                                /* switch 2 */
                func_84112158(arg0, 0xFB);
                break;
            case 46:                                /* switch 2 */
                func_84112464(arg0);
                break;
            case 47:                                /* switch 2 */
                func_84112324(arg0);
                break;
            }
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            func_84112564(arg0);
            return;
        }
        break;
    case 3:                                         /* switch 1 */
        temp_v0_3 = M2C_FIELD(D_84193DD0, u16 *, 4);
        switch (temp_v0_3) {                        /* switch 3; irregular */
        case 45:                                    /* switch 3 */
            if (arg0->unk_7E8 == 0x3C) {
                func_841206D0(arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 6;
                return;
            }
            break;
        case 47:                                    /* switch 3 */
            if (arg0->unk_7E8 == 6) {
                func_8410890C(0x100, arg0);
            }
            func_84112418(arg0);
            if (arg0->unk_7E8 == 0x3C) {
                arg0->unk_7F4 = (u16) (arg0->unk_7F4 & 0xFFFE);
                func_841206D0(arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 6;
                return;
            }
            break;
        case 46:                                    /* switch 3 */
            if (arg0->unk_7E8 == 6) {
                func_8410890C(0xFE, arg0);
            }
            if (arg0->unk_7E8 == 0x3C) {
                arg0->unk_7F4 = (u16) (arg0->unk_7F4 & 0xFFFD);
                func_841206D0(arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 6;
            }
            break;
        }
        break;
    }
}

void func_8411BAB8(ActivePokemon *arg0) {
    s32 index;
    if ((arg0->unk_7EC & 1) == 0) {
        index = func_8411E1F8(arg0);
        arg0->unk_65C = *(u16 *)((u8 *)D_84193DD0 + (index << 4) + 0xC);
    }
}

extern void func_8411EE74(ActivePokemon *);
extern u32 func_8003570C(void);
extern s32 func_8006456C(s32);
extern void func_84111248(void);
extern void func_8411FEE8(s32);
extern void func_8410C544(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern u8 * D_84193DD0;
void BattleAnim_InitializePackedModelState(ActivePokemon *arg0) {
    extern u8 D_84183AA8[];
    s32 variant;
    struct {
        u16 format_input;
        u8 side;
    } model;
    func_84111C1C();
    func_841126C8(arg0);
    func_8411EE74(arg0);
    arg0->unk_7F6 = 0;
    func_8411BAB8(arg0);
    func_8411FEE8(300);
    arg0->unk_7E8 = 0;
    if (D_841911E0->unk_98 != 33) {
        func_84111248();
        // This selector table is also raw bytes; preserve the N64 halfword order.
        D_841911E0->unk_98 = Port_ReadBE16(D_84183AA8 + (func_8003570C() & 1) * 2);
        func_8410C544(D_841911E0->camera, arg0, D_841911E0->unk_98);
    }
    model.side = func_8411E1F8(arg0);
    model.format_input = ((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2];
    variant = Port_BattleShiny(model.side, func_8006456C(model.format_input)); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, arg0->unk_65C,
        *(Func80041FA0State *)(((u8 (*)[16])(D_84193DD0 + 16))[model.side] + 8), variant);
arg0->callbacks[D_841911F4] = D_84183D50;
}

// PORT: func_800427B8 is declared in port_types.h
extern void func_84113560(s32);
void func_8411EE74(ActivePokemon *arg0);
void BattleAnim_Dispatch_086(ActivePokemon *arg0) {
    func_8411EE74(arg0);
    if (func_800427B8((arg0->unk_5C0)) != 0) {
        func_841126C8(arg0);
        func_841136E8(arg0);
        func_84112EDC(arg0);
        func_8411FEE8(0x384);
        (arg0->unk_7EA) = 0;
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
        func_841126C8(arg0);
        (arg0->displayObject.materialAlpha) = 0;
        func_84113560(0x122);
arg0->callbacks[D_841911F4] = D_84183D50;
        func_8411EE74(arg0);
    }
}

extern void func_8410C720(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
extern void func_80023A3C(s32, s32, s32);
extern void func_80024480(s32, s32);
extern s32 func_8006456C(s32);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_8410B884(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_8411EE74();
// PORT: func_8411EF08 is declared by the port (merge)
extern void func_8411FEE8(s32);
extern void func_841206D0(ActivePokemon *);
extern u8 * D_84193DD0;
void BattleAnim_UpdateCategoryCameraSequence(ActivePokemon *arg0) {
    s16 saved_camera;
    switch (arg0->unk_7F6) {
    case 1:
        arg0->displayObject.materialAlpha = 0;
        func_8411EE74(arg0);
        if (func_84113430(arg0) != 0) {
            arg0->displayObject.materialAlpha = 0;
            func_8411EF08(arg0);
            func_8410890C(290, arg0);
            func_80023A3C(5, 0, 0);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 2;
            D_841911E0->unk_44 = 0.0f;
            switch (*(u16 *)(D_84193DD0 + 4)) {
            case 33: case 34: case 41: case 56:
                func_84112158(arg0, 251);
                break;
            case 36: case 43: case 58:
                func_84112464(arg0);
                break;
            case 35: case 42: case 57:
                func_8003EF70(arg0);
                func_84112324(arg0);
                break;
            }
        }
        break;
    case 2:
        saved_camera = D_841911E0->unk_98;
        if (D_841911E0->unk_98 == 0) D_841911E0->unk_98 = 6;
        else D_841911E0->unk_98 = 0;
        if (arg0->unk_7E8 == 1) {
            func_8410B884(D_841911E0->camera, arg0, D_841911E0, arg0->displayObject.unk_01E.y);
            D_841911E0->unk_3C = 0;
        }
        if (arg0->unk_7E8 == 49) {
            if (Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2])) == 1) func_80023A3C(61, 0, 0); // PORT: LZ's shiny choice (hue_choice.c)
            else func_80023A3C(60, 0, 0);
        }
        if (arg0->unk_7E8 == 62) D_841911E0->unk_44 = 0.0f;
        if (arg0->unk_7E8 < 62) func_8410C720(D_841911E0->camera, arg0, 50.0f, 70.0f, 0.0f, 0);
        else func_8410C720(D_841911E0->camera, arg0, 75.0f, 30.0f, 0.5f, 7281);
        D_841911E0->unk_98 = saved_camera;
        if (arg0->unk_7E8 >= 97) {
            if (D_841911E0->unk_98 != 33) {
                arg0->unk_7EA = 0;
                if (D_841911E0->unk_98 == 0) D_841911E0->unk_98 = 6;
                else D_841911E0->unk_98 = 0;
                func_84111348(arg0, 26);
            }
            arg0->unk_7F4 = 0;
            arg0->unk_7F6 = 3;
        }
        break;
    case 3:
        if (*(u16 *)(D_84193DD0 + 4) == 33 || *(u16 *)(D_84193DD0 + 4) == 34 || *(u16 *)(D_84193DD0 + 4) == 41 || *(u16 *)(D_84193DD0 + 4) == 56) {
            func_84112158(arg0, 252);
            func_80024480(arg0->unk_658, 4);
        }
        arg0->unk_7E8 = 0;
        arg0->unk_7F6 = 4;
        func_84112564(arg0);
        break;
    case 4:
        if (arg0->unk_7E8 == 5) arg0->unk_7F6 = 5;
        break;
    case 5:
        switch (*(u16 *)(D_84193DD0 + 4)) {
        case 33: case 34: case 41: case 56:
            if (ModelAnim_IsFinished(arg0)) {
                func_841206D0(arg0);
                func_8411FEE8(0);
                func_84112158(arg0, 251);
                arg0->unk_7F6 = 6;
            }
            break;
        case 35: case 42: case 57:
            if (Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                if (arg0->unk_7E8 == 16) func_8410890C(256, arg0);
            } else {
                if (arg0->unk_7E8 == 6) func_8410890C(256, arg0);
            }
            func_84112418(arg0);
            if (arg0->unk_7E8 == 80) {
                arg0->unk_7F4 &= 0xFFFE;
                func_841206D0(arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 6;
            }
            break;
        case 36: case 43: case 58:
            if (Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                if (arg0->unk_7E8 == 16) func_8410890C(254, arg0);
            } else {
                if (arg0->unk_7E8 == 6) func_8410890C(254, arg0);
            }
            if (arg0->unk_7E8 == 80) {
                arg0->unk_7F4 &= 0xFFFD;
                func_841206D0(arg0);
                func_8411FEE8(0);
                arg0->unk_7F6 = 6;
            }
            break;
        }
        break;
    }
}

extern void func_8410C720(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);

/* mkdraft:func_8411C1D4 begin */
extern void func_8410C720(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);


void func_8411C1D4(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2) {
    arg1->unk_98 = 0;
    if (D_84191208->unk_7E8 == 1) {
        func_8410B884(arg1->camera, arg0, arg1, arg0->displayObject.unk_01E.y);
    }
    if (D_84191208->unk_7E8 == arg2 - 0x23) {
        arg1->unk_44 = 0.0f;
    }
    if (D_84191208->unk_7E8 < arg2 - 0x23) {
        func_8410C720(arg1->camera, arg0, 50.0f, 70.0f, 0.0f, 0);
    } else {
        func_8410C720(arg1->camera, arg0, 75.0f, 30.0f, 0.5f, 0x1C71);
    }
}
/* mkdraft:func_8411C1D4 end */

extern void func_841125A4(ActivePokemon *);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_169(ActivePokemon *arg0) {
    func_841125A4(D_8419120C);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x320);
arg0->callbacks[D_841911F4] = D_84183D50;
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

void func_8410C544(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);               /* extern */ // PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c

void func_8411C310(ActivePokemon *arg0) {
    func_84112158(D_84191208, 0xFC);
    func_80024480(D_84191208->displayObject.modelId, 4);
    func_84112158(D_8419120C, 0xFB);
    D_84191208->unk_7EA = 0;
    D_8419120C->unk_7EA = 0;
    D_84191208->unk_7F6 = 1;
    D_841911E0->unk_98 = 0;
    func_84111348(arg0, 0x1A);
    D_841911E4->unk_98 = 0;
    func_8410C544(D_841911E4->camera, D_8419120C, D_841911E4->unk_98);
    func_8411EF08((u8 *) arg0);
    arg0->displayObject.materialAlpha = 0;
    func_8411EF20((u8 *) D_8419120C);
    func_8411EE74((u8 *) D_8419120C);
    func_84112564(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_8410AE50(BattleCameraController *arg0, s16 a1, s16 a2, s16 a3, s16 a4);
extern void func_8411C1D4(ActivePokemon *, BattleCameraController *, s32);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void func_80023A3C(s32, s32, s32);
extern void func_80024480(s32, s32);
extern s32 func_8006456C(s32);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108A10(ActivePokemon *);
extern void func_8410C544(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, s32 arg2);// PORT: as defined in game/src/fragments/battle_engine/fragment79_37A6E0.c
extern void func_84111248(void);
extern void func_841112C8(void);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_8411EE74();
// PORT: func_8411EF08 is declared by the port (merge)
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateSideTrackViewportTransition(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (ModelAnim_IsFinished((u8 *)D_84191208)) {
            func_84112158(D_84191208, 251);
            func_841120AC((u8 *)D_8419120C, 251, 31);
            func_8410AE50(D_841911E0, 0, 0, 320, 240);
            func_8410AE50(D_841911E4, 320, 0, 0, 240);
            arg0->unk_7F6 = 2;
            func_84111C1C();
            func_84111348(D_84191208, 21);
            func_841113F8(D_8419120C, 22);
        }
        break;
    case 2:
        D_841911E4->unk_9E = Math_StepToS32(D_841911E4->unk_9E, 320, 30, 30);
        D_841911E4->unk_9A = 320 - D_841911E4->unk_9E;
        D_841911E0->unk_9E = 320 - D_841911E4->unk_9E;
        if (D_841911E4->unk_9E == 30) {
            func_8410890C(292, D_8419120C);
            if (Port_BattleShiny(1, func_8006456C(*(u16 *)(D_84193DD0 + 36))) == 1) func_80023A3C(61, 0, 0); // PORT: LZ's shiny choice (hue_choice.c)
            else func_80023A3C(60, 0, 0);
        }
        if (D_841911E4->unk_9E == 320) {
            func_841112C8();
            func_84111248();
            D_841911E4->unk_98 = 0;
            func_8410C544(D_841911E4->camera, D_8419120C, D_841911E4->unk_98);
            func_8411EE74(D_8419120C);
            func_8410B1CC();
            func_8411EE74(D_84191208);
            func_8411EF08(D_8419120C);
            D_8419120C->displayObject.materialAlpha = 0;
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            func_8411FEE8(0);
        } else {
            func_8410B08C();
        }
        break;
    case 3:
        func_8411FEE8(800);
        arg0->unk_7E8 = 0;
        func_8411C1D4(D_8419120C, D_841911E4, 40);
        arg0->unk_7F6 = 4;
        break;
    case 4:
        func_8411C1D4(D_8419120C, D_841911E4, 40);
        if (arg0->unk_7E8 == 40) {
            func_841113F8(D_8419120C, 26);
            D_841911E0->unk_98 = 0;
            func_84111348(D_8419120C, 26);
            func_84112158(D_8419120C, 252);
            func_80024480(D_8419120C->unk_658, 4);
            func_84112564(D_8419120C);
            func_8411FEE8(800);
            arg0->unk_7F6 = 5;
        }
        break;
    case 5:
        if (ModelAnim_IsFinished((u8 *)D_8419120C)) {
            func_84108A10((u8 *)D_84191208);
            func_84108A10((u8 *)D_8419120C);
            arg0->unk_7E8 = 0;
            func_8411FEE8(0);
            arg0->unk_7F6 = 6;
            func_84112158(D_8419120C, 251);
        }
        break;
    }
}

extern void func_8410C400(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, f32 arg2, f32 arg3, f32 arg4, s16 arg5);
extern void func_8410B884(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1, BattleCameraController *arg2, s16 arg3);
void func_8411C7B8(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2) { // PORT: typed controller (was void * at N64 offsets)
    arg1->unk_98 = 0;
    if (D_84191208->unk_7E8 == 1) {
        func_8410B884(arg1->camera, arg0, arg1, arg0->displayObject.unk_01E.y);
        arg1->unk_3C = 0;
    }
    if (arg2 == D_84191208->unk_7E8) {
        arg1->unk_44 = 0.0f;
    }
    if (D_84191208->unk_7E8 < arg2) {
        func_8410C400(arg1->camera, arg0, 50.0f, 30.0f, 0.0f, 0);
    } else {
        func_8410C400(arg1->camera, arg0, 80.0f, 30.0f, 0.5f, 0x1C71);
    }
}

#define C8_PREFIX(A) func_841125A4(D_8419120C); (A)->unk_7E8 = 0; (A)->unk_7F6 = 0; func_8411FEE8(0x320); func_84113560(0x112); func_8410AF1C(); func_84111248(); func_8410C304(D_841911E0->camera, D_84191208, D_841911E0->unk_98); func_841112C8(); func_8410C304(D_841911E4->camera, D_8419120C, D_841911E4->unk_98);
#define C8_STORE(A) (A)->callbacks[D_841911F4] = D_84183D50
void func_8411C8A0(ActivePokemon *arg0) {
    func_841125A4(D_8419120C);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x320);
    func_84113560(0x112);
    func_8410AF1C();
    func_84111248();
    func_8410C304(D_841911E0->camera, D_84191208, D_841911E0->unk_98);
    func_841112C8();
    func_8410C304(D_841911E4->camera, D_8419120C, D_841911E4->unk_98);
    D_84191208->displayObject.unk_000.unk_01 &= 0xFFFE;
    D_8419120C->displayObject.unk_000.unk_01 &= 0xFFFE;
arg0->callbacks[D_841911F4] = D_84183D50;
}

void BattleAnim_Dispatch_184(ActivePokemon *arg0) {
    if (func_84113430(arg0) != 0) {
        func_8410890C(0x112, arg0);
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_8411C7B8(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void func_80023A3C(s32, s32, s32);
extern s32 func_8006456C(s32);
extern void func_8410B104(void);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void func_8411C9DC(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        func_8411C7B8(D_84191208, D_841911E0, 0x78);
        func_8411C7B8(D_8419120C, D_841911E4, 0x78);
        if (arg0->unk_7E8 >= 0x3C) {
            s32 value = Math_StepToS32(D_841911E0->unk_A0, 0xF0, 4, 4);
            D_841911E0->unk_A0 = value;
            D_841911E4->unk_9C = D_841911E0->unk_A0;
            D_841911E4->unk_A0 = 0xF0 - D_841911E0->unk_A0;
            if (D_841911E0->unk_A0 == 0xF0) { func_8410B224(); arg0->unk_7F6 = 2; } else func_8410B08C();
        }
        if (arg0->unk_7E8 == 0) { func_80023A3C(4, 0, 0); func_80023A3C(4, 1, 0); }
        break;
    case 2:
        if (arg0->unk_7E8 == 0x6B) { s32 i = func_8411E1F8(arg0); if (Port_BattleShiny(i, func_8006456C(*(u16 *)((u8 *)D_84193DD0 + (i << 4) + 0x14))) == 1) func_80023A3C(0x3D, 0, 0); else func_80023A3C(0x3C, 0, 0); } // PORT: LZ's shiny choice (hue_choice.c)
        func_8411C7B8(D_84191208, D_841911E0, 0x78);
        func_8411C7B8(D_8419120C, D_841911E4, 0x78);
        if (arg0->unk_7E8 == 0xA0) { func_8410B104(); func_8411FEE8(0); arg0->unk_7F6 = 3; }
        break;
    }
}

extern void func_841125A4(ActivePokemon *);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_239(ActivePokemon *arg0) {
    func_841125A4(D_8419120C);
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x320);
arg0->callbacks[D_841911F4] = D_84183D50;
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

void BattleAnim_LoadCameraTrackResource(u8);                     /* extern */

void func_8411CC2C(ActivePokemon *arg0) {
    func_84112158(D_84191208, 0xFC);
    func_80024480(D_84191208->displayObject.modelId, 4);
    func_84112158(D_8419120C, 0xFB);
    D_84191208->unk_7EA = 0;
    D_8419120C->unk_7EA = 0;
    D_84191208->unk_7F6 = 1;
    D_841911E0->unk_98 = 0;
    func_84111348(arg0, 0x1A);
    func_841112C8();
    BattleAnim_LoadCameraTrackResource(4);
    func_8410C304(M2C_FIELD(D_841911E4, u8 **, 0), D_8419120C, (s32) D_841911E4->unk_98);
    func_8411EF08((u8 *) arg0);
    arg0->displayObject.materialAlpha = 0;
    func_8411EF20((u8 *) D_8419120C);
    func_8411EE74((u8 *) D_8419120C);
    func_84112564(arg0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_8410AE50(BattleCameraController *arg0, s16 a1, s16 a2, s16 a3, s16 a4);
extern s32 Math_StepToS32(s32, s32, s32, s32);
extern void func_80023A3C(s32, s32, s32);
extern void func_80024480(s32, s32);
extern s32 func_8006456C(s32);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_84108A10(ActivePokemon *);
extern void func_84111248(void);
extern void func_841112C8(void);
extern void func_84112158(ActivePokemon *arg0, s32 arg1);
extern void func_84112564(ActivePokemon *arg0);
extern void func_8411C7B8(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern void func_8411EE74();
// PORT: func_8411EF08 is declared by the port (merge)
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateSideViewportTransition(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        if (ModelAnim_IsFinished((u8 *)D_84191208)) {
            func_84112158(D_84191208, 251);
            func_841120AC((u8 *)D_8419120C, 251, 31);
            func_8410AE50(D_841911E0, 0, 0, 320, 240);
            func_8410AE50(D_841911E4, 320, 0, 0, 240);
            arg0->unk_7F6 = 2;
            func_84111C1C();
        }
        break;
    case 2:
        D_841911E4->unk_9E = Math_StepToS32(D_841911E4->unk_9E, 320, 30, 30);
        D_841911E4->unk_9A = 320 - D_841911E4->unk_9E;
        D_841911E0->unk_9E = 320 - D_841911E4->unk_9E;
        if (D_841911E4->unk_9E == 320) {
            func_841112C8();
            func_84111248();
            func_8411EE74(D_8419120C);
            func_8410B1CC();
            func_8411EE74(D_84191208);
            func_8411EE74(D_8419120C);
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 3;
            func_8411FEE8(0);
            func_8411C7B8((u8 *)D_8419120C, D_841911E4, 120);
            func_8410890C(299, D_8419120C);
            func_80023A3C(4, 1, 0);
        } else {
            func_8410B08C();
        }
        break;
    case 3:
        func_8411FEE8(180);
        func_8411C7B8((u8 *)D_8419120C, D_841911E4, 120);
        arg0->unk_7F6 = 4;
        break;
    case 4:
        if (arg0->unk_7E8 == 107) {
            if (Port_BattleShiny(func_8411E1F8(D_8419120C), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(D_8419120C)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                func_80023A3C(61, 0, 0);
            } else {
                func_80023A3C(60, 0, 0);
            }
        }
        func_8411C7B8((u8 *)D_8419120C, D_841911E4, 120);
        if (arg0->unk_7E8 == 160) {
            func_8411EF08(D_8419120C);
            D_8419120C->displayObject.materialAlpha = 0;
            func_841113F8(D_8419120C, 26);
            func_84112158(D_8419120C, 252);
            func_80024480(D_8419120C->unk_658, 4);
            func_84112564(D_8419120C);
            func_8411FEE8(800);
            arg0->unk_7F6 = 5;
        }
        break;
    case 5:
        if (ModelAnim_IsFinished((u8 *)D_8419120C)) {
            func_84108A10((u8 *)D_84191208);
            func_84108A10((u8 *)D_8419120C);
            arg0->unk_7E8 = 0;
            func_8411FEE8(0);
            arg0->unk_7F6 = 6;
            func_84112158(D_8419120C, 251);
        }
        break;
    }
}

extern void func_84111248();
extern void func_841125A4(ActivePokemon *);
extern void func_84113560(s32);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_232(ActivePokemon *arg0) {
    func_841125A4(D_8419120C);
    func_841112C8();
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x320);
    func_84113560(0x12A);
    func_84111248();
    func_8410C304(D_841911E0->camera, D_84191208, D_841911E0->unk_98);
    D_84191208->displayObject.unk_000.unk_01 &= 0xFFFE;
    D_8419120C->displayObject.unk_000.unk_01 &= 0xFFFE;
arg0->callbacks[D_841911F4] = D_84183D50;
}

void BattleAnim_Dispatch_233(ActivePokemon *arg0) {
    if (func_84113430(arg0) != 0) {
        (arg0->unk_7E8) = 0;
        (arg0->unk_7F6) = 1;
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_80023A3C(s32, s32, s32);
extern s32 func_8006456C(s32);
extern void func_8410890C(s32, ActivePokemon *);
extern void func_8411C7B8(ActivePokemon *arg0, BattleCameraController *arg1, s32 arg2);
extern void func_8411FEE8(s32);
extern u8 * D_84193DD0;
void BattleAnim_UpdateTimedEffectSequence(ActivePokemon *arg0) {
    switch (arg0->unk_7F6) {
    case 1:
        func_8411C7B8((void *)D_84191208, D_841911E0, 220);
        if (arg0->unk_7E8 == 100) {
            func_8410890C(298, arg0);
            func_80023A3C(4, 0, 0);
            arg0->unk_7F6 = 2;
        }
        break;
    case 2:
        if (arg0->unk_7E8 == 207) {
            if (Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2])) == 1) { // PORT: LZ's shiny choice (hue_choice.c)
                func_80023A3C(61, 0, 0);
            } else {
                func_80023A3C(60, 0, 0);
            }
        }
        func_8411C7B8((void *)D_84191208, D_841911E0, 220);
        if (arg0->unk_7E8 == 260) {
            func_8411FEE8(0);
            arg0->unk_7F6 = 3;
        }
        break;
    }
}

void BattleAnim_Dispatch_204(ActivePokemon *arg0) {}

void BattleAnim_Dispatch_205(ActivePokemon *arg0) {}

extern void func_84108A10(ActivePokemon *);
extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern ActivePokemon *func_8411E164(ActivePokemon *arg0);
extern void func_8411FEE8(s32);
void BattleAnim_Dispatch_211(ActivePokemon *arg0) {
    u8 *result;
    arg0->unk_7E8 = 0;
    arg0->unk_7F6 = 0;
    func_8411FEE8(0x154);
    func_841126C8(arg0);
    arg0->displayObject.unk_000.unk_01 |= 1;
    result = (u8 *)func_8411E164(arg0);
    result[1] = (u8)(result[1] & 0xFFFE);
    func_84111C44();
    func_84112290(arg0);
    func_84108A10(arg0);
    arg0->unk_7EA = 0;
    func_84111348(arg0, 0x18);
    func_8002B2FC();
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84111348(ActivePokemon *arg0, s32 arg1);
extern void func_8411FEE8(s32);
void func_8411D388(ActivePokemon *arg0) {
    f32 position[3];
    f32 distance;
    s16 angleY;
    s16 angleX;

    switch (arg0->unk_7F6) {
    case 0:
        Camera_ComputeEyeFromAngles(&D_84190428.unk_60.at, (u8 *)position, D_841911E0->unk_40, D_841911E0->unk_3C, D_841911E0->unk_3E);
        func_80037120(&D_84190428.unk_60.eye, position, (f32 *)&distance, &angleY, &angleX);
        if ((distance <= 1.75f) && (arg0->unk_7E8 >= 6)) {
            arg0->unk_7E8 = 0;
            arg0->unk_7F6 = 1;
            func_84111348(arg0, 7);
        }
        break;
    case 1:
        if (arg0->unk_7E8 == 50) {
            arg0->unk_7F6 = 2;
            func_8411FEE8(0);
        }
        break;
    }
}

extern void func_80024480(s32, s32);
void BattleAnim_Dispatch_008(ActivePokemon *arg0) {
    (arg0->unk_7E8) = 0;
    if (func_841139D0(arg0) == 0) {
        func_84112158(arg0, 0xFC);
        func_80024480((arg0->unk_658), 2);
    }
    func_8411FEE8(0x12C);
arg0->callbacks[D_841911F4] = D_84183D50;
}

void BattleAnim_Dispatch_009(ActivePokemon *arg0) {
    func_841139D0(arg0);
    if ((arg0->displayObject.modelId) == 0xFC) {
        if ((arg0->unk_7E8) == 0x3C) {
            func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
        }
    } else if ((ModelAnim_IsFinished(arg0) != 0) || ((arg0->unk_7E8) == 0x78)) {
        func_8411FEE8(0);
arg0->callbacks[D_841911F4] = D_84183D50;
    }
}

extern void func_84111D64(ActivePokemon *, s32);
void BattleAnim_Dispatch_246(ActivePokemon *arg0) {
    arg0->unk_7E8 = 0;
    func_84111E50(arg0, -1);
    func_84111D64(arg0, *(s8 *)(D_84193FA0 + 0x7C));
    func_84111E80(arg0, 0);
    func_84111DB4(arg0, 0);
arg0->callbacks[D_841911F4] = D_84183D50;
}

extern void func_84112158(ActivePokemon *, s32);
extern void func_841125F4(ActivePokemon *arg0, s32 arg1);
void BattleAnim_Dispatch_247(ActivePokemon *arg0) {
    if (ModelAnim_IsFinished(arg0) != 0) {
        func_84112158(arg0, 0xFB);
        func_841206D0((u8 *)arg0);
        func_841125F4(arg0, 0);
        arg0->unk_7E8 = 0;
    }
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

s32 func_8006A3E0();                                /* extern */
s32 func_8006AC70();                                /* extern */
void BattleAnim_LoadCameraTrackResource(u8);                         /* extern */

void func_8411D65C(void) {
    s32 temp_v1;

    temp_v1 = func_8006A3E0() & 0xFF00;
    switch (temp_v1) {                              /* irregular */
    case 0x300:
        if ((D_841910D8 >= 9) && (D_841910D8 < 0xD)) {
            BattleAnim_LoadCameraTrackResource(5);
            return;
        }
        if (func_8006AC70() == 0) {
            BattleAnim_LoadCameraTrackResource(5);
            return;
        }
        BattleAnim_LoadCameraTrackResource((func_8003570C() % 5U) & 0xFF);
        return;
    case 0x0:
        BattleAnim_LoadCameraTrackResource((func_8003570C() % 5U) & 0xFF);
        return;
    case 0x400:
        BattleAnim_LoadCameraTrackResource((func_8003570C() % 5U) & 0xFF);
        return;
    case 0x200:
        if ((D_841910D8 >= 0x17) && (D_841910D8 < 0x1D)) {
            BattleAnim_LoadCameraTrackResource((func_8003570C() % 5U) & 0xFF);
            return;
        }
        BattleAnim_LoadCameraTrackResource(5);
        return;
    case 0x600:
        BattleAnim_LoadCameraTrackResource(5);
        return;
    default:
        BattleAnim_LoadCameraTrackResource((func_8003570C() % 5U) & 0xFF);
        return;
    }
}

// PORT: func_800428F8 is declared in port_types.h
extern void func_8003F818(SceneBackgroundRequest *, void *);
extern s32 func_8006456C(s32);
extern void func_841125A4(ActivePokemon *arg0);
extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
extern u8 * D_84193DD0;
void BattleAnim_InitializeActorFromSide(ActivePokemon *arg0) {
    u16 *requested_species;
    s32 variant;
    u8 side;
    arg0->unk_5BC.word = 0;
    requested_species = (u16 *)&arg0->unk_65C;
    arg0->unk_65C = arg0->unk_658 = ((s16 (*)[8])D_84193DD0)[func_8411E1F8(arg0)][6];
    side = func_8411E1F8(arg0);
    variant = Port_BattleShiny(func_8411E1F8(arg0), func_8006456C(((u16 (*)[8])(D_84193DD0 + 16))[func_8411E1F8(arg0)][2])); // PORT: LZ's shiny choice (hue_choice.c)
    func_84112FD0(arg0->unk_5C0, *requested_species, *(Func80041FA0State *)(((u8 (*)[16])(D_84193DD0 + 16))[side] + 8), variant);
    func_800428F8(arg0->unk_5C0);
    func_8411281C(arg0);
    func_84113014(arg0);
    func_8411293C(arg0, &arg0->displayObject, 0);
    if (arg0 == D_84191208) *(s16 *)(D_84193FA0 + 116) = arg0->unk_658;
    *(s16 *)(D_84193FA0 + 118) = arg0->unk_658;
    func_84112704(arg0);
    func_841242C0();
    if (arg0->unk_658 == 50 || arg0->unk_658 == 51) arg0->displayObject.unk_000.unk_02 &= ~0x40;
    if (arg0 == D_84191208) func_841125A4(arg0);
    func_8003F818(&D_84193DD8, D_8419051C);
    func_8411EFE4(arg0);
    func_841125A4(arg0);
    func_8411283C(arg0);
    arg0->unk_7EA = 0;
    arg0->unk_61F = 255;
    arg0->unk_7EC &= ~1;
    if (arg0 == D_84191208) D_84193FA0[52] = 1;
    else D_84193FA0[65] = 1;
}

void func_8411D9B4(void) {
    extern u8 D_84190410;
    extern u8 D_84190411;
    extern u8 D_841911FA;
    extern void BattleAnim_InitializeActorFromSide(ActivePokemon *);
    extern void func_8411D65C(void);

    ((ActivePokemon *)*(u8 **)&D_84191208)->unk_7EC = 0;
    ((ActivePokemon *)*(u8 **)&D_8419120C)->unk_7EC = 0;
    ((ActivePokemon *)*(u8 **)&D_84191208)->unk_7F4 = 0;
    ((ActivePokemon *)*(u8 **)&D_8419120C)->unk_7F4 = 0;
    BattleAnim_InitializeActorFromSide(*(u8 **)&D_84191208);
    BattleAnim_InitializeActorFromSide(*(u8 **)&D_8419120C);
    D_84190410 = 0;
    D_84190411 = 0;
    D_841911FA = 0;
    func_8411D65C();
}

void func_8411DA2C(ActivePokemon *arg0) {
    BattleAnim_RunObjectCallbacks(arg0);
}

/* mkdraft:func_8411DA4C begin */
extern void func_8411DA2C();

void func_8411DA4C(void) {
    D_84191208->unk_7EC &= ~1;
    D_8419120C->unk_7EC &= ~1;
    func_8411FF1C();
    func_8411DA2C((u8 *)D_84191208);
    func_8411DA2C((u8 *)D_8419120C);
    func_841120A4((u8 *)D_84191208);
    func_841120A4((u8 *)D_8419120C);
    func_8411FEFC();
    BattleAnim_ClearFinishedEventTrack((u8 *)D_84191208);
    BattleAnim_ClearFinishedEventTrack((u8 *)D_8419120C);
}
/* mkdraft:func_8411DA4C end */

extern u8 D_84190410;
extern u8 D_84190411;
extern void func_8411DA2C(ActivePokemon *arg0);
void BattleAnim_UpdateBothSideCallbacks(void) {
    D_84191208->unk_7EC |= 1;
    D_8419120C->unk_7EC |= 1;
    if (D_84190410 == 0) {
        func_841242D8();
        func_8411FF1C();
        func_8411DA2C((u8 *)D_84191208);
        func_8411DA2C((u8 *)D_8419120C);
        func_8411FEFC();
    } else {
        func_841242D8();
        func_8411FF1C();
        if (D_84190411 != 0) func_8411DA2C((u8 *)D_84191208);
        if (D_84190411 != 0) func_8411DA2C((u8 *)D_8419120C);
        func_841120A4((u8 *)D_84191208);
        func_841120A4((u8 *)D_8419120C);
        if (D_84190411 != 0) func_8411FEFC();
    }
    BattleAnim_ClearFinishedEventTrack((u8 *)D_84191208);
    BattleAnim_ClearFinishedEventTrack((u8 *)D_8419120C);
}

s32 func_8411DBF4(s32 arg0) {
    /* Case bodies are emitted in *source* order, not case-value order --
     * recovered from jtbl_841893D4's actual call targets: retail's switch
     * declares case 30 before case 3 and case 5. */
    switch (arg0) {
    case 0: BattleAnim_AllocateSideObjects(); break;
    case 1:
    case 2: func_8411DA4C(); break;
    case 30: BattleAnim_UpdateBothSideCallbacks(); break;
    case 3: func_8411D9B4(); break;
    case 5: n_alResampleParam(); break;
    }
    return 0;
}
