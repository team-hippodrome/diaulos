#include "global.h"
#include "fragment64_shared.h" // PORT: the twinkle pool types
#include "controller.h"
#include "fragment1.h"
#include "78D0.h"
#include "fragments/minigame_shared_library/fragment64.h"
#include "8470.h"
#include "4CC20.h"
#include "3280.h"
#include "65820.h"
#include "47580.h"
#include "4420.h"

void func_835035F0(void) {
    switch (D_83503BB4) {
        case 0:
            func_83503048();
            break;
        case 1:
            func_83503188();
            break;
        case 2:
            func_83503324();
            break;
        case 3:
            func_835034A8();
            break;
        case 4:
            func_83503548();
            break;
    }
}

extern void Audio_PlayCue(s32, s32);
s32 func_83503678(s32 arg0) {
    s32 result = arg0;
    if (*(s32 *)((u8 *)&D_83503BA8 + 4) == 2) {
        result = arg0 + 1;
    }
    if (((D_80087200->buttonsPressed & 0x8000) != 0) &&
        (*(s32 *)((u8 *)&D_83503BA8 + 0x14) == 1) &&
        (*(s32 *)((u8 *)&D_83503BA8 + 0x30) == 0xFF)) {
        *(s32 *)((u8 *)&D_83503BA8 + 0x2C) = -1;
        arg0 = result;
        Audio_PlayCue(2, result);
        result = arg0;
        if (*(s32 *)((u8 *)&D_83503BA8 + 4) >= 2) {
            *(s32 *)((u8 *)&D_83503BA8 + 4) = 2;
            return 0x1770;
        }
    }
    return result;
}

/* Keep jtbl_83503E64's first three words in the late-rodata block so the
 * compiler-generated jtbl_83503E50 precedes them at the retail boundary. */
// PORT: func_83503720 (hand-maintained assembly in the decomp) is in C at the end of this file
s32 func_83503720(s32);

s32 func_83503720(s32);
void func_835038BC(void) {
    s32 temp_v0;
    s32 var_s0;

    var_s0 = 0;
    StageLoader_RunFrames(2);
    StageFade_StartFromOpaque(0x1E);
    do {
        Game_ReadInputs();
        func_83502EF0();
        temp_v0 = func_83503720(var_s0);
        var_s0 = temp_v0;
    } while (temp_v0 != 5);
}

/* mkdraft:func_83503918 begin */
extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];


extern unk_D_83503E80 D_83503E80;

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: ResourceManager_Init is declared in port_types.h
// PORT: ResourceManager_LoadImage is declared in port_types.h
extern void func_8004C4B0(s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08E3C(void *arg0, s32 arg1);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_32AEF0.c
// PORT: StageContext_Activate is declared in port_types.h
extern void func_80047610(void);
extern void func_8004C398(void);


s32 func_83503918(s32 arg0, void *arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)

    D_83503E80 = *(unk_D_83503E80 *)arg1;
    main_pool_push_state(0x474C4344);
    Gfx_InitDisplayListBuffers(0x20000, 0);
    sp24 = StageContext_Allocate(1, 1, 2, 0, 2, 1);
    ResourceManager_Init(7);
    if (D_83503E84 == 0) {
        gCastleClear_83503F50 = ResourceManager_LoadImage(0x1A);
    } else {
        gCastleClear_83503F50 = ResourceManager_LoadImage(0xD);
    }
    func_8004C4B0(0x49);
    ResourceManager_LoadTextureFile(0x136);
    ResourceManager_LoadTextureFile(0x102);
    ResourceManager_LoadTextureFile(0x101);
    ResourceManager_LoadTextureFile(0x44);
    ResourceManager_LoadTextureFile(0x35);
    gCastleClear_835040D8 = func_87F08E3C(ResourceManager_GetTexture(0x136, 0), 0x0F000000);
    Font_Init(0x10, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_8350026C();
    func_87F0DBE0(D_83503F58, sp24);
    StageContext_Activate(sp24);
    func_835038BC();
    StageLoader_RunFrames(2);
    StageContext_Deactivate();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x474C4344);
    return 0;
}
/* mkdraft:func_83503918 end */

// PORT: C for the decomp's hand-maintained func_83503720 (hand_asm/fragments/gym_leader_castle_clear/func_83503720_manual.s), translated
// from its instructions: the state machine of this fragment's loop (func_835038BC). The jump table jtbl_83503E64 holds
// cases 0..4 at 0x83503758, 0x835037D4, 0x8350383C, 0x8350384C and 0x83503880.
extern s32 D_83503DAC;
// PORT: D_83503AC0 (s32[]) and D_83503F30 are declared in variables.h
extern u8 StageContext_GetFadeMode(void);
extern void Audio_PlayMusic(s32);
extern void Audio_FadeOutMusic(s32);
extern void StageContext_SetClearColor(u16);
extern s32 StageFade_StartFromTransparent(s32);
// PORT: func_87F034CC is declared in fragment64.h
// PORT: func_87F0DC4C is declared in fragment64.h
s32 func_83503720(s32 arg0) {
    s32 *state = &D_83503BA8;

    state[0] = arg0;
    switch ((u32)arg0) {
        case 0:
            D_83503DAC = 0;
            if (StageContext_GetFadeMode() != 0) {
                break;
            }
            state[0] = 2;
            if (((s16 *)&D_83503E80)[2] == 0 && ((s16 *)&D_83503E80)[0] == 1) {
                Audio_PlayMusic(0x58);
            } else {
                Audio_PlayMusic(0x5F);
            }
            if (D_83503AC0[0] == 0) {
                Audio_PlayCue(0xA5, 0);
                D_83503AC0[0] = 1;
            }
            break;
        case 1:
            gCastleClear_83503F50 = 0;
            if (state[5] == 1) {
                D_83503DAC = func_83503678(D_83503DAC);
            }
            if (D_83503DAC >= 0x177A) {
                Audio_FadeOutMusic(2);
                state[0] = 3;
                StageContext_SetClearColor(1);
                StageFade_StartFromTransparent(0xF);
            }
            break;
        case 2:
            func_835035F0();
            break;
        case 3:
            if (StageContext_GetFadeMode() == 1) {
                state[2] = 2;
                func_87F034CC(&D_83503F30.pool);
                state[0] = 4;
                state[4] = 0;
            }
            break;
        case 4:
            state[4]++;
            if (state[4] >= 6) {
                state[0] = 5;
            }
            break;
    }
    func_87F0DC4C(D_83503F58);
    return state[0];
}
