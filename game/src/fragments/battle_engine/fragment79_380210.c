#include "global.h"
#include "DiaulosPort.h" // PORT: Port_StickClaim (analog to digital)
#include "controller.h"
#include "fragment79.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
s32 func_8411E1F8(ActivePokemon *);


extern u8 D_8418393C;
extern s32 func_8411DC80(u16, s32 *, s32);
extern void func_841203B4(u8 *, f32, f32);
extern void func_84120BB4(S1_unk_D_86002F34_00C *, ActivePokemon *);
extern void func_8410DFC4(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern u8 *D_84193DD0;
extern s32 D_841911EC;
// PORT: func_8410C934 is declared by the port (merge)
extern void BattleAnim_UpdateCameraWave(u8 *, ActivePokemon *);

extern void func_8410DFC4(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern s32 func_8411DC80(u16, s32 *, s32);
void BattleAnim_ModelDispatch_093(u8 *arg0, ActivePokemon *arg1) {
    extern s32 func_8411DC80(u16, s32 *, s32);
    extern void func_8410DFC4(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
    extern void func_8410E688(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
    extern u8 D_8418393C;

    D_841911E8 = func_8410B330(arg0);
    func_841203B4((u8 *)&((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy, D_841911E8->unk_88, 0.05f); // PORT: was arg0 + 0x2C, the N64 offset
    if (func_8411DC80(arg1->unk_61F,
            (s32 *)&D_8418393C, 8) == 0) {
        func_8410DFC4(arg0, arg1);
        func_8410E688(arg0, arg1);
    }
}

extern void func_8411EF20(ActivePokemon *);
// PORT: func_8410C934 is declared by the port (merge)
// PORT: func_8411EF08 is declared by the port (merge)
extern s32 D_841911EC;
void BattleAnim_ModelDispatch_113(u8 *arg0, u8 *arg1) {
 D_841911E8=func_8410B330(arg0);
 if(D_841911E8==D_841911E0){func_8410AFD4();func_8411EF08(arg1);}else{func_8411EF20(arg1);}
 func_8410C934(arg0,arg1,D_841911E8->unk_98);
 D_841911E8->stages[D_841911EC].update = D_84184148;
}

// PORT: func_8410C934 is declared by the port (merge)
// PORT: func_8411EF08 is declared by the port (merge)
extern void func_8411EF20(ActivePokemon *arg0);
extern s32 D_841911EC;
void BattleAnim_ModelDispatch_141(u8 *arg0, ActivePokemon *arg1) {
    D_841911E8 = func_8410B330(arg0);
    if (D_841911E8 == D_841911E0) {
        func_8411EF08((u8 *)arg1);
    } else {
        func_8411EF20((u8 *)arg1);
    }
    func_8410C934(arg0, arg1, D_841911E8->unk_98);
    D_841911E8->stages[D_841911EC].update = D_84184148;
}

extern f32 D_80088E50[];
extern f32 D_80087E50[];
void BattleAnim_UpdateCameraWave(u8 *arg0, ActivePokemon *arg1) {
    f32 vertical;
    f32 distance;
    f32 offset;
    s16 angle;
    s16 elevation;
    D_841911E8 = func_8410B330(arg0);
    if (D_841911E8 != D_841911E4) {
        // PORT: the camera's eye and at (N64 offsets 168 and 180)
        func_80037120(&((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye, &((S1_unk_D_86002F34_00C *)arg0)->unk_60.at, &distance, &elevation, &angle);
        D_841911E8->unk_96 += 14560;
        func_841203B4((u8 *)&D_841911E8->unk_8C, 0.0f, 0.16f);
        // ROM 0x84110BBC uses lhu: wrap the phase before indexing the cosine table.
        offset = D_841911E8->unk_8C * D_80088E50[(u16)D_841911E8->unk_96 >> 4];
        vertical = offset / 3.0f;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye.y += vertical;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.at.y += vertical;
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.eye.x += offset * D_80087E50[(u16)(angle + 16384) >> 4];
        ((S1_unk_D_86002F34_00C *)arg0)->unk_60.at.x += offset * D_80087E50[(u16)(angle + 16384) >> 4];
    }
}

extern u8 *D_84193DD0;
extern void Vec3f_SetComponentsDuplicate(f32 *, f32, f32, f32);
void BattleAnim_UpdateCameraFromInput(u8 *arg0, u8 *arg1) {
    D_841911E8 = func_8410B330(arg0);
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 44), the N64 offset
    switch (*(u16 *)(D_84193DD0 + 4)) {
    case 48: case 49: case 50: case 51: case 52: case 53:
        Vec3f_SetComponentsDuplicate(&D_841911E8->camera->unk_60.at.x, 0.0f, 40.0f, 0.0f);
        if (D_80087200->buttonsHeld & 0x400) D_841911E8->unk_74 -= 8;
        if (D_80087200->buttonsHeld & 0x800) D_841911E8->unk_74 += 8;
        D_8419120C->displayObject.unk_000.unk_01 |= 1;
        break;
    default:
        if (*(s16 *)(D_84193FA0 + 144) != 0) {
            if (D_80087200->buttonsHeld & 4) D_841911E8->camera->unk_60.at.y -= 4;
            if (D_80087200->buttonsHeld & 8) D_841911E8->camera->unk_60.at.y += 4;
            if (D_80087200->buttonsHeld & 1) D_841911E8->camera->unk_60.at.x -= 4;
            if (D_80087200->buttonsHeld & 2) D_841911E8->camera->unk_60.at.x += 4;
            if (D_80087200->buttonsHeld & 0x400) D_841911E8->unk_74 -= 8;
            if (D_80087200->buttonsHeld & 0x800) D_841911E8->unk_74 += 8;
            break;
        }
    }
    Port_StickClaim(PORT_STICK_XY); // PORT: the stick is read here (analog to digital leaves it alone)
    if (D_80087200->stickXNorm != 0.0f) {
        D_841911E8->unk_92 += (s16)(D_80087200->stickXNorm * 8.0f);
    }
    if (D_80087200->stickYNorm != 0.0f) {
        D_841911E8->unk_90 += (s16)(D_80087200->stickYNorm * 8.0f);
    }
    Camera_ComputeEyeFromAngles(&D_841911E8->camera->unk_60.at, &D_841911E8->camera->unk_60.eye,
        D_841911E8->unk_74, D_841911E8->unk_90, D_841911E8->unk_92);
}

extern void BattleAnim_UpdateCameraWave(u8 *, ActivePokemon *);
extern void func_8410DFC4(S1_unk_D_86002F34_00C *arg0, ActivePokemon *arg1);
extern s32 func_8411DC80(u16, s32 *, s32);
void BattleAnim_ModelDispatch_009(u8 *arg0, ActivePokemon *arg1) {
    s32 index;

    index = func_8411E1F8(arg1);
    if (((*(u16 *)((u8 *)(D_84193DD0) + (index << 4) + 0x12)) & 2) == 0) {
        func_8410DFC4(arg0, (void *)arg1);
    }
    if (func_8411DC80(D_841911E8->unk_98,
            (s32 *)&D_84183960, 0x10) != 0) {
        func_8410E688(arg0, (void *)arg1);
    } else {
        func_8410E7D0(arg0, (void *)arg1);
    }
    BattleAnim_UpdateCameraWave(arg0, arg1);
}

extern void func_84108940(u8 *, s32);
void BattleAnim_ModelDispatch_176(S1_unk_D_86002F34_00C *arg0, s32 arg1) {
    D_841911E8 = func_8410B330(arg0);
    func_84108940(&arg0->unk_60.at, 0);
}

extern void func_8411EFE4(ActivePokemon *arg0);// PORT: as defined in game/src/fragments/battle_engine/fragment79_38D510.c
void BattleAnim_ModelDispatch_022(u8 *arg0, ActivePokemon *arg1) {
    D_841911E8 = func_8410B330(arg0);
    func_84120BB4(arg0, arg1);
    func_8411EFE4(arg1);
    func_8410C934(arg0, arg1, (D_841911E8->unk_98));
    D_841911E8->stages[D_841911EC].update = D_84184148;
}

void BattleAnim_ModelDispatch_023(u8 *arg0, u8 *arg1) {
    ((S1_unk_D_86002F34_00C *)arg0)->unk_24.fovy = 45.0f; // PORT: was *(f32 *)(arg0 + 0x2C), the N64 offset
    BattleAnim_UpdateCameraHeightTarget(arg0, arg1);
}

void BattleAnim_ModelDispatch_015(u8 *arg0, ActivePokemon *arg1) {
    D_841911E8 = func_8410B330(arg0);
    func_84120BB4(arg0, arg1);
    func_8410C934(arg0, arg1, (D_841911E8->unk_98));
    func_8411EFE4(arg1);
    func_8411EF08((u8 *) arg1);
    D_841911E8->stages[D_841911EC].update = D_84184148;
}
