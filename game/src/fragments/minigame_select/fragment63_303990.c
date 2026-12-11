#include "global.h"
#include "fragment63.h"
#include "44E70.h"
#include "585D0.h"
#include "fragments/minigame_actor_framework/fragment48.h"
#include "36300.h"
#include "39C70.h"
#include "3FBE0.h"
#include "3280.h"
#include "3A00.h"
#include "4CC20.h"
#include "8470.h"
#include "controller.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u8* Asset_LoadToSegment(s32, u8*, u8*, s32);
void Gfx_FreeDisplayListBuffers(void);
void Gfx_InitDisplayListBuffers(s32, s32);
void func_80006148(ControllerState *arg0); // PORT: as defined in src/6670.c
void func_80006158(void);
// PORT: func_80008514 is declared in port_types.h
void func_80008574(void);
void func_80027EE0(u16);
u8 *func_80047588(s32 flags, s32 side); // PORT: as defined in src/47580.c
void func_80047610(void);
// PORT: func_8004C09C is declared in port_types.h
void func_8004C398(void);
s32 func_80055948(s32);
void func_87E13654(void);
void func_87F0DBE0(u8*, s32);
void func_87F0EECC(void);
void func_87F0EFA0(void*, u8, s32);
// PORT: StageContext_Allocate is declared in port_types.h



void func_87E00020(void) {
    D_87E1BA20->unk_2E04 = 0;
}

void func_87E00030(void) {
    D_87E1BA20->unk_2E04 = 1;
}

void func_87E00044(void) { func_8004C8C0(260); func_8004C8C0(424); }

// PORT: main_pool_push_state is declared in main_pool.h

void func_87E0006C(void) {
    main_pool_push_state(0x4D464D53);
    func_87E00044();
    func_87E02794(&D_87E1BA20->unk_28, D_87E1BA20->session);
    func_87E03594(&D_87E1BA20->unk_2B0, D_87E1BA20->session);
    func_87E0520C(&D_87E1BA20->unk_4B8, D_87E1BA20->session);
}

// PORT: main_pool_pop_state is declared in main_pool.h

void func_87E000D4(void) {
    func_87E01628();
    main_pool_pop_state(0x4D464D53);
}

void func_87E00100(s32 arg0) {
    *(s32 *)(D_87E1BA20->session + 0x21F8) = arg0;
    D_87E1BA20->phase = 6;
    func_87E17F74(&D_87E1BA20->unk_2260, D_87E1BA20->session);
}


void func_87E00148(void) {
    D_87E1BA20->phase = 0;
    func_87E01EB0(&D_87E1BA20->unk_28);
    func_87E015C0(0);
}

extern void func_87F0F3E4(void *arg0);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_3312D0.c
void func_87E00184(void) {
    func_87F0F3E4(D_87E1BA20->session);
    func_87E03CEC(&D_87E1BA20->unk_2B0);
    D_87E1BA20->phase = 1;
}

extern void func_87F0F390(void *arg0);// PORT: as defined in game/src/fragments/minigame_shared_library/fragment64_3312D0.c
void func_87E001CC(void) {
    func_87E03D28(&D_87E1BA20->unk_2B0);
    func_87F0F390(D_87E1BA20->session);
}


void func_87E00204(void) {
    D_87E1BA20->phase = 3;
    func_87E04A14(&D_87E1BA20->unk_4B8);
}

// Returns the index of the lowest set bit among bits 0-3 of the byte at
// arg0 + 0x2182, or -1. arg0 is the pointer word at D_87E1BA20 + 0x0, which this
// file passes as s32 (see func_87E0027C).
s32 func_87E0023C(u8 *arg0) { // PORT: the session pointer (was s32)
    s32 result = -1;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (((u8 *)arg0)[0x2182] & (1 << i)) {
            result = i;
            break;
        }
    }
    return result;
}

s32 func_87E0023C(u8 *);
void func_87E015C0(s32 arg0);
void func_87E0027C(void) {
    D_87E1BA20->phase = 4;
    func_87E06D8C(&D_87E1BA20->unk_734, D_87E1BA20->session);
    func_87E07AC4(&D_87E1BA20->unk_734, func_87E0023C(D_87E1BA20->session));
    func_87E015C0(1);
}


void func_87E002E4(void) {
    D_87E1BA20->phase = 5;
    func_87E08BEC(&D_87E1BA20->unk_8C4, D_87E1BA20->session);
}

extern void func_800225C4(s32);

void func_87E00320(s32 *arg0) {
    D_87E1BA20->result = 0xFF;
    *arg0 = 2;
    StageFade_StartFromTransparent(0xF);
    func_800225C4(0xF);
}

extern void func_80021ED8(s32);
s32 func_8002806C();

void func_87E00360(void) {
    if (func_8002806C() != 0x48) {
        func_80021ED8(0x48);
    }
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: func_8004D690 is declared in port_types.h
extern void *GeoNode_CreateContainer(void *, void *);
extern void func_87E107B4(MinigameSelectView *);

void func_87E00394(void) {
    void *pool = MainPool_AllocState(main_pool_get_available(), 0);

    D_87E1BA20->geoRoot = process_geo_layout(pool, D_87E19670);
    MainPool_FinalizeAllocation(pool);
    D_87E1BA20->unk_3114 = 0;
    func_87F0E390(&D_87E1BA20->unk_3108, D_87E1BA20->session);
    func_8004C8C0(418);
    D_87E1BA20->images[0] = func_8004D690(18);
    D_87E1BA20->images[1] = D_87E1BA20->images[0];
    D_87E1BA20->images[2] = D_87E1BA20->images[0];
    D_87E1BA20->bgMode = 0;
    D_87E1BA20->prevBgMode = 0;
    D_87E1BA20->bgFade = 0;
    ModelRenderer_InitDisplayRoots();
    GeoNode_CreateContainer(NULL, &D_87E1B9C0);
    GeoNode_CreateContainer(NULL, &D_87E1B9D8);
    GeoNode_CreateContainer(NULL, &D_87E1B9F0);
    GeoNode_CreateContainer(NULL, &D_87E1BA08);
    func_87E107B4(&D_87E1BA20->unk_24C8);
    D_87E1BA20->unk_2E04 = 1;
    func_87E13380(&D_87E1BA20->unk_2E08);
    switch (*(s32 *)(D_87E1BA20->session + 0x2184)) {
        case 0:
            func_87E0006C();
            func_87E00148();
            func_80021ED8(72);
            break;
        case 1:
            D_87E1BA20->bgMode = 1;
            D_87E1BA20->bgFade = 9;
            func_87E0027C();
            func_87E00360();
            break;
        case 2:
            D_87E1BA20->bgMode = 1;
            D_87E1BA20->bgFade = 9;
            func_87E002E4();
            break;
        case 3:
        case 4:
            func_87E0006C();
            func_87E00148();
            func_87E00360();
            break;
        case 6:
            func_87E00100(*(s32 *)(D_87E1BA20->session + 0x21F8));
            func_87E00360();
            break;
        case 5:
            func_87E00100(*(s32 *)(D_87E1BA20->session + 0x21F8));
            func_87E00360();
            break;
    }
}

extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c

void func_87E00590(void) {
    GeoRender_AdvanceFrameCounter();
    Geo_RenderRootNode(D_87E1BA20->geoRoot);
}

// PORT: func_8004C990 is declared in port_types.h
// PORT: func_8004D19C is declared in port_types.h
// PORT: func_8004D150 is declared in port_types.h

void func_87E005C0(void) {
    void *var_sp24; // PORT: a pointer (was 32-bit)

    var_sp24 = func_8004C990(418, 0);
    func_8004D19C(0, 0, var_sp24, 0, 0);
    func_8004D150(160, 0, var_sp24, 0, 1, 0);
    gSPDisplayList(D_800D0510++, D_80094F50);
}

extern void func_800468A0(u8 *);
void func_87E00648(s32 arg0) {
    switch (arg0) {
        case 2:
            gSPDisplayList(D_800D0510++, D_80094DE0);
            gDPSetFillColor(D_800D0510++, 0x00010001);
            gDPFillRectangle(D_800D0510++, 0, 0, 319, 239);
            break;
        case 0:
            func_800468A0(D_87E1BA20->images[arg0]);
            break;
        case 1:
            gSPDisplayList(D_800D0510++, D_80094E38);
            func_87E005C0();
            break;
    }
}

// PORT: func_80046634 is declared in 44E70.h


void func_87E0072C(void) {
    s32 i;
    f32 ratio;

    if (D_87E1BA20->bgFade == 9) {
        func_87E00648(D_87E1BA20->bgMode);
    } else {
        func_87E00648(D_87E1BA20->prevBgMode);
        ratio = (f32)D_87E1BA20->bgFade / 9.0f;

        gDPPipeSync(D_800D0510++);
        gDPSetCycleType(D_800D0510++, G_CYC_1CYCLE);
        gDPSetTexturePersp(D_800D0510++, G_TP_NONE);
        gDPSetRenderMode(D_800D0510++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetCombine(D_800D0510++, 0xFFD3FF, 0xFFA4FE7F);

        for (i = 0; i < 3; i++) {
            if (i == D_87E1BA20->bgMode) {
                gDPPipeSync(D_800D0510++);
                {
                    Gfx *g = D_800D0510++;
                    g->words.w0 = 0xFB000000;
                    g->words.w1 = (u8)(255.0f * ratio);
                }

                switch (D_87E1BA20->bgMode) {
                    case 2:
                        gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFEFB7D);
                        gSPTextureRectangle(D_800D0510++, 0, 0, 320 << 2, 240 << 2, 0, 0, 0, 1024, 1024);
                        break;
                    case 0:
                        func_80046634(D_87E1BA20->images[D_87E1BA20->bgMode]);
                        break;
                    case 1:
                        func_87E005C0();
                        break;
                }
            }
        }
    }

    D_87E1BA20->bgFade++;
    if (D_87E1BA20->bgFade >= 10) {
        D_87E1BA20->bgFade = 9;
    }
}

extern void BgStage_DrawFrame(void);
extern void GfxImage_ClearDepthRectangle(Gfx **, s32, s32, s32, s32);
extern void func_87F0DFB4(u8 *);
extern void StageLoader_UpdateSegments(void);

void func_87E00A84(void) {
    BgStage_DrawFrame();
    func_87E0072C();
    GfxImage_ClearDepthRectangle(&D_800D0510, 0, 0, 320, 240);
    if (D_87E1BA20->unk_2E04 == 0) {
        func_87E11AB8();
    }
    switch (D_87E1BA20->phase) {
        case 4:
            func_87E079FC(&D_87E1BA20->unk_734);
            func_87E00590();
            break;
        case 0:
            func_87E0276C(&D_87E1BA20->unk_28);
            func_87E00590();
            break;
        case 1:
            func_87E03448(&D_87E1BA20->unk_2B0);
            func_87E00590();
            break;
        case 3:
            func_87E053D0(&D_87E1BA20->unk_4B8);
            func_87E00590();
            break;
        case 5:
            func_87E0A918(&D_87E1BA20->unk_8C4);
            break;
        case 6:
            func_87E183A0(&D_87E1BA20->unk_2260);
            func_87E00590();
            break;
        case 2:
            break;
    }
    func_87E13458();
    func_87F0DFB4(D_87E1BA20->unk_30F4);
    if (D_87E1BA20->unk_2E04 == 1) {
        func_87E11AB8();
    }
    StageLoader_UpdateSegments();
    func_80008648();
}

void func_87E00BDC(s32 *arg0) {
    s32 result;
    s32 state;
    result = func_87E182A8(&D_87E1BA20->unk_2260);
    if (result != 0) {
        state = result;
        func_87E17F48();
        switch (state) {
        case 1:
            func_87E0006C();
            func_87E00148();
            break;
        case 2:
            D_87E1BA20->result = 0xFE;
            *arg0 = 2;
            StageFade_StartFromTransparent(5);
            break;
        }
    }
}


void func_87E00C70(s32 *arg0) {
    s32 state = func_87E021CC(&D_87E1BA20->unk_28);

    if (state != 5) {
        func_87E01F04(&D_87E1BA20->unk_28);
        switch (state) {
            case 1:
                *(s32 *)(D_87E1BA20->session + 0x2184) = 2;
                func_87E00184();
                break;
            case 0:
                *(s32 *)(D_87E1BA20->session + 0x2184) = 1;
                func_87E00184();
                break;
            case 2:
                func_87E000D4();
                func_87E00100(0);
                break;
            case 3:
                func_87E000D4();
                func_87E00100(2);
                break;
            case 4:
                func_87E00320(arg0);
                break;
        }
    }
}

/* mkdraft:func_87E00D54 begin */
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);

// size = 0x6C0


void func_87E00D54(void) {
    s32 i;
    s32 result;
    s32 buttons;
    unk_func_87E00D54_Record *record;
    u8 *state;
    u8 *base;

    buttons = func_8005D8C0();
    state = D_87E1BA20->session;
    base = state;
    result = 0;
    for (i = 0; i < 4; i++) {
        record = (unk_func_87E00D54_Record *)(base + i * 0x6C0);
        if (!record->unk_6B8_30 &&
            (state[0x2182] & (1 << i)) != 0 &&
            (buttons & (1 << i)) != 0) {
            result = 1;
        }
    }
    if (result != 0) {
        func_87E10EA8(6);
        func_87E10F2C(0);
    }
    D_87E1BA20->phase = 2;
    D_87E1BA20->unk_3114 = 0;
}
/* mkdraft:func_87E00D54 end */

void func_87E00E04(s32 *arg0) {
    D_87E1BA20->unk_3114 += 1;
    if (D_87E1BA20->unk_3114 >= 5) {
        func_87F0EFA0(D_87E1BA20->session, (D_87E1BA20->session)[0x2182], 1);
        switch ((D_87E1BA20->session)[0x2182]) {
            case 15:
                switch ((D_87E1BA20->session)[0x2180]) {
                    case 0:
                        func_87E000D4();
                        func_87E0027C();
                        break;
                    case 1:
                        func_87E000D4();
                        func_87E002E4();
                        break;
                }
                break;
            default:
                func_87E00204();
                break;
        }
    }
}

void func_87E00ED4(s32 *arg0) {
    s32 temp_v0;
    temp_v0 = func_87E04114(&D_87E1BA20->unk_2B0);
    if (temp_v0 != 2) {
        func_87E001CC();
        switch (temp_v0) {
        case 0:
            func_87E00D54();
            return;
        case 1:
            func_87E00148();
            break;
        }
    }
}


void func_87E00F4C(s32 *arg0) {
    s32 state = func_87E04ED4(&D_87E1BA20->unk_4B8);

    if (state != 5) {
        func_87E04AA4(&D_87E1BA20->unk_4B8);
        switch (state) {
            case 0:
            case 1:
            case 2:
            case 3:
                switch ((D_87E1BA20->session)[0x2180]) {
                    case 0:
                        func_87E000D4();
                        func_87E0027C();
                        break;
                    case 1:
                        func_87E000D4();
                        func_87E002E4();
                        break;
                }
                break;
            case 4:
                func_87E00184();
                break;
        }
    }
}

// state is func_87E0132C's loop state, passed through func_87E0123C. Setting it to 2 makes that
// loop wait for the fade started here to reach fade mode 1 (same exit as func_87E01128).
void func_87E0101C(s32 *state) {
    s32 result;

    result = func_87E078DC(&D_87E1BA20->unk_734);
    // FAKE: redundant guard, the switch has no case 2; diff score 460 without it.
    if (result != 2) {
        switch (result) {
        case 0:
            switch (*(u8 *)(D_87E1BA20->session + 0x2180)) {
            case 0:
                D_87E1BA20->result = *(s8 *)(D_87E1BA20->session + 0x2183);
                *state = 2;
                StageFade_StartFromTransparent(5);
                break;
            case 1:
                func_87E07B74(&D_87E1BA20->unk_734);
                func_87E000D4();
                func_87E002E4();
                break;
            }
            break;
        case 1:
            func_87E07B74(&D_87E1BA20->unk_734);
            func_87E0006C();
            if (*(u8 *)(D_87E1BA20->session + 0x2182) == 15) {
                func_87E00184();
            } else {
                func_87E00204();
            }
            func_87E015C0(0);
            break;
        }
    }
}

void func_87E01128(s32 *arg0) {
    s32 mode = func_87E0A620(&D_87E1BA20->unk_8C4);
    switch (mode) {
    case 3:
        func_87E0006C();
        func_87E00148();
        func_87E13654();
        return;
    case 1:
        D_87E1BA20->result = *(s8 *)(D_87E1BA20->session + 0x2183);
        *arg0 = 2; // PORT: arg0 is the loop state pointer (was cast through s32, truncating the host pointer)
        StageFade_StartFromTransparent(5);
        return;
    case 2:
        func_87E0006C();
        switch (*(u8 *)(D_87E1BA20->session + 0x2180)) {
        case 0:
            func_87E0027C();
            break;
        case 1:
            if (*(u8 *)(D_87E1BA20->session + 0x2182) == 15) {
                func_87E00184();
            } else {
                func_87E00204();
            }
            break;
        default:
            func_87E00148();
            break;
        }
        break;
    }
}

extern void func_87C037C0(void *, void *);
extern void func_87F0DC4C(u8 *);

void func_87E0123C(s32 *arg0) {
    func_87C037C0(D_87E1BA20->unk_2E08.projection, ((S1_unk_D_86002F58_004_000_000 *)D_87E1BA20->geoRoot)->unk_0C); // PORT: the root node's +0xC field (N64 offset), typed; N64 0x3074
    switch (D_87E1BA20->phase) {
        case 0:
            func_87E00C70(arg0);
            break;
        case 1:
            func_87E00ED4(arg0);
            break;
        case 2:
            func_87E00E04(arg0);
            break;
        case 3:
            func_87E00F4C(arg0);
            break;
        case 4:
            func_87E0101C(arg0);
            break;
        case 5:
            func_87E01128(arg0);
            break;
        case 6:
            func_87E00BDC(arg0);
            break;
    }
    func_87E119DC();
    func_87E133F0();
    func_87F0DC4C(D_87E1BA20->unk_30F4);
}

u8 StageContext_GetFadeMode(void);
s32 func_87E0132C(s32 arg0) {
    s32 sp1C;

    sp1C = arg0;
    switch (arg0) {                                 /* irregular */
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            sp1C = 1;
        }
        break;
    case 1:
        func_87E0123C(&sp1C);
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            sp1C = 3;
        }
        break;
    }
    return sp1C;
}

s32 func_87E0132C(s32);
u32 func_87F0F468(void);
void func_80064D28(void);
void func_87E013AC(void) {
    s32 var_s0;

    var_s0 = 0;
    func_800086A4(2);
    StageFade_StartFromOpaque(5);
    do {
        if (func_87F0F468() == -1U) {
            func_80064D28();
        }
        var_s0 = func_87E0132C(var_s0);
        func_87E00A84();
    } while (var_s0 != 3);
}

extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];

// PORT: the screen state, C-owned at its host size (D_87E1BA28 on the N64)
static unk_D_87E1BA20 sMinigameSelectState;

s32 func_87E01424(s32 arg0, u8 *arg1) { // PORT: arg1 is the session record (was s32)
    void *display; // PORT: a pointer (was 32-bit)
    u8 *ptr;
    u8 *end;

    main_pool_push_state(0x4D475345); // 'MGSE'
    func_80055948(3);
    func_80027EE0(0xFFF);
    func_80035700(Port_XcheckOsGetCount(4, "func_87E01424", (u32)osGetTime())); // PORT: mini-game cross-check (xcheck.c)
    // FAKE: both pointer assignments share one source line; diff score 30 without it.
    ptr = (u8 *)D_800CE060, end = (u8 *)&D_800CE060[4]; // PORT: host ControllerState stride, stop at the array end (D_800CE100 is not adjacent on the host)
    do {
        func_80006148((ControllerState *)ptr);
        ptr += sizeof(ControllerState);
    } while (ptr != end);
    Gfx_InitDisplayListBuffers(0x20000, 0);
    display = StageContext_Allocate(0, 0, 2, 1, 2, 1);
    D_87E1BA20 = &sMinigameSelectState; // PORT: C-owned (was the lifted D_87E1BA28)
    D_87E1BA20->session = arg1;
    func_87F0DBE0(D_87E1BA20->unk_30F4, display);
    func_8004C09C(295);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_87E1144C(&D_87E1BA20->unk_24C8, D_87E1BA20->session);
    func_80047588(D_87E1BA20->unk_24C8.errors | 1, 0); // N64 0x2784
    func_87F0EECC();
    func_87E11248(&D_87E1BA20->unk_24C8);
    func_87E00394();
    func_80008514(display);
    func_87E013AC();
    func_80008574();
    func_80006158();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x4D475345); // 'MGSE'
    return D_87E1BA20->result;
}

void func_87E015C0(s32 arg0)
{
  s32 temp_v1;
  if (((!D_87E1BA20) && (!D_87E1BA20)) && (!D_87E1BA20))
  {
  }
  temp_v1 = D_87E1BA20->bgMode;
  if (arg0 != temp_v1)
  {
    D_87E1BA20->prevBgMode = temp_v1;
    D_87E1BA20->bgMode = arg0;
    D_87E1BA20->bgFade = 0;
  }
}

extern void func_87C03B60(u8 *arg0, Vec3f *arg1, s8 *arg2);// PORT: as defined in game/src/fragments/minigame_actor_framework/fragment48_2597B0.c

void func_87E015F4(Vec3f *arg0, s8 *arg1) { // PORT: pointers (were s32)
    func_87C03B60(D_87E1BA20->unk_2E08.projection, arg0, arg1); // N64 0x3074
}

extern void func_87F02340(S1_GraphNode *);

void func_87E01628(void) {
    func_87F02340(D_80126420);
    func_87F02340(&D_87E1B9C0);
    func_87F02340(&D_87E1B9D8);
    func_87F02340(&D_87E1B9F0);
    func_87F02340(&D_87E1BA08);
}

MinigamePlayerGlow *func_87E0167C(void) {
    return &D_87E1BA20->unk_8C4.glow; // N64 0x2234
}

extern void func_87F0DBFC(u8 *, s32, u8, s32);

void func_87E0168C(s32 arg0, u8 arg1, s32 arg2) {
    func_87F0DBFC(D_87E1BA20->unk_30F4, arg0, arg1, arg2);
}

MinigameInput *func_87E016C8(void) {
    return &D_87E1BA20->unk_3108;
}

s32 func_87E016D8(void *arg0)
{
  s32 var_v1;
  u8 temp_v0;
  ;
  var_v1 = 0;
  if ((*((u8 *) (((u8 *) arg0) + 0x2182))) & 1)
  {
    var_v1 = 1;
  }
  if ((*((u8 *) (((u8 *) arg0) + 0x2182))) & 2)
  {
    var_v1 += 1;
  }
  if ((*((u8 *) (((u8 *) arg0) + 0x2182))) & 4)
  {
    var_v1 += 1;
  }
  if ((*((u8 *) (((u8 *) arg0) + 0x2182))) & 8)
  {
    var_v1 += 1;
  }
  return var_v1;
}
