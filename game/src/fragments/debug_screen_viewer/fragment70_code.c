#include "global.h"
#include "controller.h"
#include "fragment70.h"
#include "3280.h"
#include "4420.h"
#include "47580.h"
#include "4420.h"
#include "4CC20.h"
#include "4EE50.h"
#include "4F800.h"
#include "65820.h"
#include "78D0.h"
#include "7A50.h"
#include "35D40.h"
#include "3A00.h"
#include "8470.h"


s32 func_8F200020(s32 kind, UiNode* node) { // PORT: a host UiNode (x, y at +8, +0xA)
    switch (kind) {
    case 0:
        break;
    case 1:
        /* Apply all held directions before clamping the signed coordinates. */
        if (D_80087200->buttonsRepeat & 0x800) {
            *(s16*)((u8*)node + 0xA) -= 1;
        }
        if (D_80087200->buttonsRepeat & 0x400) {
            *(s16*)((u8*)node + 0xA) += 1;
        }
        if (D_80087200->buttonsRepeat & 8) {
            *(s16*)((u8*)node + 0xA) -= 10;
        }
        if (D_80087200->buttonsRepeat & 4) {
            *(s16*)((u8*)node + 0xA) += 10;
        }
        if (D_80087200->buttonsRepeat & 2) {
            *(s16*)((u8*)node + 8) -= 10;
        }
        if (D_80087200->buttonsRepeat & 1) {
            *(s16*)((u8*)node + 8) += 10;
        }
        if (*(s16*)((u8*)node + 0xA) < -960) {
            *(s16*)((u8*)node + 0xA) = -960;
        } else if (*(s16*)((u8*)node + 0xA) > 0) {
            *(s16*)((u8*)node + 0xA) = 0;
        }
        if (*(s16*)((u8*)node + 8) < -640) {
            *(s16*)((u8*)node + 8) = -640;
        } else if (*(s16*)((u8*)node + 8) > 640) {
            *(s16*)((u8*)node + 8) = 640;
        }
        break;
    }
    return 0;
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8*, s32*);
// PORT: UiScript_Build is declared in 4EE50.h
// PORT: UiNode_SetCallback is declared in 4EE50.h

void func_8F20015C(void) {
    void *allocation; // PORT: pointers (were s32)
    void *script;

    if (D_8F200904 != D_8F200908) {
        main_pool_pop_state(0x73636C64);
        main_pool_push_state(0x73636C64);
        script = UiScript_Load(D_8F200908 = D_8F200904);
        UiScript_LoadResources(script, NULL);
        allocation = MainPool_AllocState(main_pool_get_available(), 0);
        D_8F20090C = UiScript_Build(allocation, script);
        MainPool_FinalizeAllocation(allocation);
        UiNode_SetCallback(D_8F20090C, func_8F200020, NULL);
    }
}


void func_8F200214(void) {
    D_8F200904 = 0;
    D_8F200908 = -1;
    D_8F20090C = 0;
    D_8F200910 = 1;
    D_8F200870 = 1;
    D_8F200874 = 1;
}

void func_8F200250(void) {
}

extern char D_8F200880[], D_8F200898[], D_8F2008A8[], D_8F2008C0[], D_8F2008D0[], D_8F2008E4[];

void func_8F200258(void) {
    s32 x;
    s32 y;
    s32 font;

    Font_ResetDrawState();
    font = 16;
    x = 320;
    y = 40;
    if (D_8F200870 == 0) {
        font = 2;
        x = 160;
        y = 20;
    }
    Font_SetActive(font, 0);
    Font_EnableTwoCycleTexturing();
    Font_SetEnvColor(255, 255, 255, 255);
    Font_SetPrimColor(0, 0, 255, 255);
#ifdef VERSION_JP
    Font_PrintfAligned(x, y, 1, D_8F200880);
#else
    if (Game_GetLanguageMode() == 0) {
        Font_PrintfAligned(x, y, 1, D_8F200880);
    } else {
        Font_PrintfAligned(x, y, 1, D_8F200898);
    }
#endif
    Font_DisableTwoCycleTexturing();
    x = 40;
    y = 400;
    if (D_8F200870 == 0) {
        x = 20;
        y = 200;
    }
#ifdef VERSION_JP
    Font_Printf(x, y, D_8F2008A8, D_8F200904);
#else
    if (Game_GetLanguageMode() == 0) {
        Font_Printf(x, y, D_8F2008A8, D_8F200904);
    } else {
        Font_Printf(x, y, D_8F2008C0, D_8F200904);
    }
#endif
    x = 40;
    y = 430;
    if (D_8F200870 == 0) {
        x = 20;
        y = 215;
    }
#ifdef VERSION_JP
    Font_Printf(x, y, D_8F2008D0, *(s16*)((u8*)(u32)D_8F20090C + 8), *(s16*)((u8*)(u32)D_8F20090C + 0xA));
#else
    if (Game_GetLanguageMode() == 0) {
        Font_Printf(x, y, D_8F2008D0, D_8F20090C->x, D_8F20090C->y);
    } else {
        Font_Printf(x, y, D_8F2008E4, D_8F20090C->x, D_8F20090C->y);
    }
#endif
    Font_EndDraw();
}

void func_8F200424(void) {
    UiNode *value;
    BgStage_DrawFrame();
    GfxImage_FillCurrent(&D_800D0510, 0x5295);
    value = D_8F20090C;
    if (value != NULL) {
        UiTree_Draw(value);
    }
    func_8F200250();
    if (D_8F200874 != 0) {
        func_8F200258();
    }
    BgStage_AdvanceFrame();
}


s32 func_8F200494(void) {
    s32 count = ((BinArchive *)ResourceManager_GetArchive(6))->num_files; // PORT: was the archive's N64 header (+0x1C, +0xC)
    s32 result = 0;

    if (D_80087200->buttonsRepeat & 0x200) {
        if (--D_8F200904 < 0) {
            D_8F200904 = count - 1;
        }
    }
    if (D_80087200->buttonsRepeat & 0x100) {
        if (++D_8F200904 > count - 1) {
            D_8F200904 = 0;
        }
    }
    if (D_80087200->buttonsPressed & 0x20) {
        D_8F200874 ^= 1;
    }
    if (D_80087200->buttonsPressed & 0x8000) {
        D_8F200910 = 1;
    } else if (D_80087200->buttonsPressed & 0x4000) {
        result = 1;
    } else if (D_80087200->buttonsRepeat & 0x10) {
        result = 2;
    }
    return result;
}

s32 func_8F200588(s32 arg0) {
    s32 result = arg0;
    s32 temp_v0;

    switch (arg0) {
    case 0:
        if (StageContext_GetFadeMode() == 0) {
            result = 1;
        }
        break;
    case 1:
        temp_v0 = func_8F200494();
        if (temp_v0 != 0) {
            if (temp_v0 == 1) {
                result = 2;
                StageFade_StartFromTransparent(5);
            } else if (temp_v0 == 2) {
                result = 3;
            }
        }
        break;
    case 2:
        if (StageContext_GetFadeMode() == 1) {
            result = 4;
        }
        break;
    }
    return result;
}

// PORT: StageContext_Allocate is declared in port_types.h
// PORT: StageContext_Activate is declared in port_types.h

void func_8F20063C(void) {
    s32 state = 0;
    s32 running;
    s32 frames;

    do {
        main_pool_push_state(0x7265736F);
        /* The original configuration reads the signed low byte of this halfword. */
        StageContext_Activate(StageContext_Allocate((s8)D_8F200870 /* PORT: the low byte of the s16 (+1 on the big-endian N64) */, 0, 2, 0, 2, 1));
        StageLoader_RunFrames(2);
        StageFade_StartFromOpaque(5);
        main_pool_push_state(0x73636C64);
        do {
            if (D_8F200910 != 0) {
                D_8F200910 = 0;
                func_8F20015C();
            }
            Game_ReadInputs();
            func_8F200424();
            state = func_8F200588(state);
            /* Preserve this case layout and the two independent loop flags. */
            switch (state) {
            case 4:
                running = 0;
                frames = 0;
                break;
            default:
                frames = 1;
                running = 1;
                break;
            case 3:
                state = 0;
                frames = 0;
                running = 1;
                D_8F200910 = 1;
                D_8F200908 = -1;
                break;
            }
        } while (frames);
        StageContext_Deactivate();
        main_pool_pop_state(0x7265736F);
        if (D_8F200870 == 1) {
            D_8F200870 = 0;
        } else {
            D_8F200870 = 1;
        }
    } while (running);
}

// PORT: ResourceManager_Init is declared in port_types.h
extern u8 D_1000000[], D_446E30[], D_447D00[];
extern void func_80047610(void);
extern void func_8004C398(void);

/* Both unused incoming words retain their original stack homes. */
s32 fragment70_main(s32 arg0, s32 arg1) {
    main_pool_push_state(0x53435256);
    Gfx_InitDisplayListBuffers(0x10000, 0);
    D_8F200900 = ResourceManager_Init(0x113);
    Font_Init(0x3F, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, D_446E30, D_447D00, 0);
    func_8F200214();
    func_8F20063C();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x53435256);
    return 0;
}
