#include "global.h"
#include "fragment73.h"
#include "3280.h"
#include "4420.h"
#include "44E70.h"
#include "47580.h"
#include "4CC20.h"
#include "65820.h"
#include "78D0.h"
#include "audio_cue_dispatch.h"
#include "43700.h"
#include "229E0.h"


extern void PokeIcon_InitResourceArchives(void);
extern f32 D_8F500990[];
void func_8F500020(void) {
    // PORT: the decomp keeps the preview state in a function-scope static pinned at 0x8F5009A0 (datamig_bss.ld); on the
    // host that is a private copy the later readers (D_8F5009A8.., D_8F5009B4, D_8F5009B8) never see. Write the
    // lifted globals instead, with the host pointers (were s32 / N64 offsets into the preview state).
    ModelPreviewState *preview;
    S1_unk_D_86002F34_00C *camera;
    void *context = PokeIcon_AllocLoadContext(1);

    PokeIcon_InitResourceArchives();
    D_8F5009A8 = 0;
    D_8F5009AA = 0;
    D_8F5009AC = 1;
    (&D_8F5009AC)[1] = func_8002263C();
    D_8F5009B0 = 0;
    D_8F5009B4 = context;
    preview = ModelPreview_Create(context, 0x80, 0x80);
    D_8F5009B8 = (u8 *)preview;
    func_80042D54((u8 *)preview, 0);
    D_8F5009BC = NULL;
    preview->flags &= 0xFFFD;
    preview->flags &= 0xFFFB;
    func_80042FBC(preview, 0xAC);
    preview->scale *= D_8F500990[0];
    camera = ((S1_GraphNode *)preview->layout)->unk_0C;
    Camera_ComputeEyeFromAngles(&camera->unk_60.at, &camera->unk_60.eye, 1250.0f, 0x71C, 0);
}

extern void func_8004972C(s32, s32, s32, s32);
// PORT: func_8004C874 is declared in port_types.h
extern s32 func_8004C594(s32, s32);
s16 D_8F500980[2] = { 0x28, 0x29 };
void func_8F500130(void) {
    s16* selected;
    s32 y;
    s16* item;
    char buffer[64];
    s32 i;
    s32 footerEntry;

    func_800498C4();
    selected = &D_8F5009A8;
    func_800496A4(16, 0);
    Font_EnableTwoCycleTexturing();
    func_8004972C(0, 0, 255, 255);
    func_800497E4(255, 255, 255, 255);
    func_800495F8(320, 120, 1, func_8004C874(0x42, 9));
    Font_DisableTwoCycleTexturing();
    func_800496A4(8, 0);
    func_8004C594(3, D_8F5009AC);
    for (i = 0, item = D_8F500980, y = 190; i < 2; i++, item++) {
        if (i == *selected) {
            func_8004972C(255, 255, 0, 255);
        } else {
            func_8004972C(255, 255, 255, 255);
        }
        func_800495BC(160, y, func_8004C8A0(buffer, 64, 0x42, *item));
        y += 24;
    }
    func_800496A4(8, 0);
    func_8004972C(255, 255, 255, 255);
    selected = &D_8F5009AA;
    func_8004C594(3, *selected);
    func_8004989C(22);
    footerEntry = *selected != 0 ? 0x2A : 0x2B;
    func_800495F8(320, 280, 3, func_8004C8A0(buffer, 64, 0x42, footerEntry));
    func_800499EC();
}

void func_8F5002F4(void) {
    static s32 sX = 0xC0;
    static s32 sY = 0x118;
    u8 *p;
    s32 i;
    s32 off;

    p = D_8F5009BC;
    gSPDisplayList(D_800D0510++, D_80094E38);
    gDPSetRenderMode(D_800D0510++, 0x0F0A7008, 0);
    for (i = 0; i < 8; i++) {
        Gfx_DrawTextureRgba16(sX, sY + i * 0x10, 0x80, 0x10, p + i * 0x1000, 0x80, 0);
        Gfx_DrawTextureRgba16(sX + 0x80, sY + i * 0x10, 0x80, 0x10, p + i * 0x1000, 0x80, 0);
    }
}

s32 D_8F50098C = 0;
f32 D_8F500990[4] = { 0.6f, 0.0f, 0.0f, 0.0f };

extern s32 ModelAnim_IsFinished(void*);
// PORT: ModelAnim_SetResourceAnimation is declared in port_types.h
u8 *D_8F5009BC; // PORT: C-owned so it holds the 8-byte pixel pointer
extern void BgStage_DrawFrame(void);
extern void func_800468A0(u8 *);
extern void Ui_DrawAnimatedTextureMarker(s16, s16);
extern void func_80008648(void);
void func_8F500414(void) {
    s16* animation;
    u8* node = ((ModelPreviewState *)D_8F5009B8)->model; // PORT: typed (was +0x1C)

    animation = &D_8F5009B0;
    if (ModelAnim_IsFinished(node)) {
        if (*animation == 0) {
            if (D_8F5009AA != 0) {
                *animation = 7;
            }
        } else {
            if (D_8F5009AA == 0) {
                *animation = 0;
            }
        }
        ModelAnim_SetResourceAnimation(D_8F5009B4, node, -1);
        ModelAnim_SetResourceAnimation(D_8F5009B4, node, *animation);
    }
    D_8F5009BC = func_80043678(D_8F5009B8);
    BgStage_DrawFrame();
    func_800468A0(D_8F5009A0);
    func_8F5002F4();
    func_8F500130();
    gSPDisplayList(D_800D0510++, D_80094E38);
    Ui_DrawAnimatedTextureMarker(120, D_8F5009A8 * 24 + 194);
    func_80008648();
}

#include "35D60.h"
#include "controller.h"


extern void func_800225C4(s32);
extern void func_80022644(s32);


s32 func_8F500544(void) {
    s16* sel = &D_8F5009A8;
    s32 result = 0;
    s32 prev = sel[0];
    s32 prevSel = sel[2];
    s16* cur = &D_8F5009A8;
    s16* pick = &D_8F5009AC;
    // FAKE: D_8F5009AE is the column count, the s16 stored directly after the picked
    // column, so pick + 1 is its address. Naming the symbol instead puts its address
    // constant in the case-0 block; deriving it from pick keeps `lui`/`lh` inside each
    // clamp arm (score 270 without this line).
    s16* lim = pick + 1;
    s16* alt = &D_8F5009AA;

    if ((D_80087200->buttonsRepeat) & 0x800) {
        *cur = *cur - 1;
        if (*cur < 0) {
            *cur = 0;
        }
    }
    if ((D_80087200->buttonsRepeat) & 0x400) {
        *cur = *cur + 1;
        if (*cur >= 2) {
            *cur = 1;
        }
    }
    if (prev != *cur) {
        func_800226C0(1);
    }
    switch (*cur) {
    case 0:
        if ((D_80087200->buttonsRepeat) & 0x200) {
            *pick = *pick - 1;
            if (*pick <= 0) {
                *pick = *lim;
            }
        }
        if ((D_80087200->buttonsRepeat) & 0x100) {
            *pick = *pick + 1;
            if (*pick >= *lim) {
                *pick = 1;
            }
        }
        if (prevSel != *pick) {
            func_800226C0(1);
        }
        if ((D_80087200->buttonsPressed) & 0x8000) {
            // FAKE: a named s32 copy of the picked column. Passing D_8F5009AC straight
            // to the call hoists its `lui` above the buttonsPressed load; through a
            // local, the column address is materialized in this block and loaded in
            // the `jal` delay slot, as retail does (score 230 without these two lines;
            // an s16 local scores 35).
            s32 v = *pick;
            func_80022644(v);
            *alt = *pick;
        } else if (((D_80087200->buttonsPressed) & 0x4000) && *alt != 0) {
            *alt = 0;
            func_800225C4(0x28);
        }
        break;
    case 1:
        if ((D_80087200->buttonsPressed) & 0x8000) {
            result = 1;
            func_800226C0(2);
        }
        break;
    }
    return result;
}

extern u8 StageContext_GetFadeMode(void);
extern void StageFade_StartFromTransparent(s32);
s32 func_8F500774(s32 incoming) {
    s32 state = incoming;
    switch (incoming) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            state = 1;
        }
        break;
    case 1:
        if (func_8F500544() != 0) {
            state = 2;
            StageFade_StartFromTransparent(5);
            func_80035424(10);
        }
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            state = 3;
        }
        break;
    }
    return state;
}

extern void StageFade_StartFromOpaque(s32);
extern void func_800086A4(s32);
void func_8F500810(void) {
    s32 temp_v0;
    s32 var_s0;

    var_s0 = 0;
    func_800086A4(2);
    StageFade_StartFromOpaque(5);
    do {
        func_80064D28();
        func_8F500414();
        temp_v0 = func_8F500774(var_s0);
        var_s0 = temp_v0;
    } while (temp_v0 != 3);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: func_8004C09C is declared in port_types.h
extern s32 func_8004C4B0(s32);
// PORT: func_8004D690 is declared in port_types.h
extern u8 D_1000000[], D_446E30[], D_447D00[];
// PORT: func_80008514 is declared in port_types.h
extern void func_80008574(void);
extern void func_80047610(void);
extern void func_8004C398(void);
s32 fragment73_main(s32 arg0, s32 arg1) {
    void *configuration; // PORT: a pointer (was 32-bit)
    main_pool_push_state(0x42474D50);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    configuration = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    func_8004C09C(7);
    func_8004C8C0(0x79);
    func_8004C4B0(0x42);
    D_8F5009A0 = func_8004D690(0x16);
    func_80047588(0x18, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_8F500020();
    func_80008514(configuration);
    func_8F500810();
    func_80008574();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x42474D50);
    return 0;
}
