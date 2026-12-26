#include "global.h"
#include "fragment45.h"
#include "4CC20.h"
#include "4F800.h"
#include "C180.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/academy_shared_library/fragment43.h"
#include "26850.h"
#include "39C70.h"
#include "3280.h"
#include "3A00.h"
#include "4EE50.h"
#include "8470.h"
#include "controller.h"
extern void _bzero(void *, s32);
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
u16 func_8AB023EC(); // the declaration this file uses below



extern void func_8AB00B78(s32);

// Quiz debug strings. No retail code references them.
const char D_8AB11810[] = "Clear ReTest_koumoku[] !!!!!!!!!!!!!\n";
const char D_8AB11838[] = "InitQuizKentei() start\n";
const char D_8AB11850[] = "InitQuizKentei() end\n";
const char D_8AB11868[] = "\n";
const char D_8AB1186C[] = "func_QUIZ_SEQ_MONDAI() INIT    QUIZ_TOTAL_NUM_MAX = %d\n";
const char D_8AB118A4[] = "func_QUIZ_SEQ_KAITOU()\n";
const char D_8AB118BC[] = "kaitou_rireki[%d] = %d\n";
const char D_8AB118D4[] = "RESULT[%2d]  ReTest_koumoku = %d\n";
const char D_8AB118F8[] = "QuizInfo->mode = %d\n";
const char D_8AB11910[] = "QUIZ_MODE_KENTEI_1 Clear!!!\n";
const char D_8AB11930[] = "QUIZ_MODE_KENTEI_2 Clear!!!\n";
const char D_8AB11950[] = "QUIZ_MODE_KENTEI_3 Clear!!!\n";

void func_8AB05A00(void) { s32 i; s32 value; value = -1; i = 2; *(u8 *)(D_8AB11D0C + 0x16) = value; *(u8 *)(D_8AB11D0C + 4) = value; *(u8 *)(D_8AB11D0C + 5) = value; do { *(u8 *)(D_8AB11D0C + i + 4) = value; *(u8 *)(D_8AB11D0C + i + 5) = value; *(u8 *)(D_8AB11D0C + i + 6) = value; *(u8 *)(D_8AB11D0C + i + 7) = value; i += 4; } while (i != 0xA); }

extern s32 func_8AB072E4();
s32 func_8AB05A6C(s32 arg0, UiNode *arg1) {
    s16 offset[2];
    s16 x;
    s16 y;
    u8 *color;

    color = D_8AB16A18;
    switch (arg0) {
    case 0:
        arg1->status &= 0xFFFD;
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0;
        break;
    case 1:
        if (D_8AB16958 == 8) {
            UiTree_GetDrawOrigin(offset);
            x = arg1->x + offset[0];
            y = arg1->y + offset[1];
            func_8AB00BC4(x, y, D_8AB1269C / 2 + 1, color[0], color[1], color[2]);
            D_8AB1695C->status |= 2;
        } else {
            D_8AB1695C->status &= 0xFFFD;
        }
        break;
    }
    return 0;
}


// PORT: UiNode_SetCallback is declared in 4EE50.h
// PORT: func_8AC05E40 is declared in fragment43.h
// PORT: func_8AC06D8C is declared in fragment43.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: main_pool_get_available is declared in main_pool.h
extern void *UiScript_Load(s32);
extern void UiScript_LoadResources(u8* cursor, s32* errors);// PORT: as defined in game/src/4CC20.c
// PORT: UiScript_Build is declared in 4EE50.h
extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
// PORT: func_8AC00270 is declared in fragment43.h
// PORT: func_8AC03D24 is declared in fragment43.h

void *func_8AB05B88(void) {
    void *temp_v0; // PORT: pointers (were s32)
    void *var_s0;
    UiNode *a2;
    UiNode *a3;
    UiNode **ap = &D_8AB167AC;

    _bzero(D_8AB12CB0, sizeof(D_8AB12CB0)); // PORT: N64 0x250
    temp_v0 = UiScript_Load(0xE0);
    UiScript_LoadResources(temp_v0, 0);
    var_s0 = (void **)MainPool_AllocState(main_pool_get_available(), 0);
    D_8AB167A0 = UiScript_Build(var_s0, temp_v0);
    D_8AB16A14 = process_geo_layout(var_s0, &D_8AB1124C);
    MainPool_FinalizeAllocation(var_s0);
    func_8AC06E98(D_8AB167A0);
    D_8AB167A0->status |= 1;
    D_8AB167A0->status |= 2;
    D_8AB167A4 = func_8AC06D8C(D_8AB167A0, 0x6A6F6231);
    D_8AB167A8 = func_8AC06D8C(D_8AB167A0, 0x6A6F6232);
    UiNode_SetCallback(func_8AC06D8C(D_8AB167A0, 0x6579655F), func_8AC00270, NULL);
    D_8AB167AC = func_8AC06D8C(D_8AB167A0, 0x6D6F6E64);
    UiNode_SetCallback(D_8AB167AC, TextLabel_DrawCallback, &D_8AB167B0);
    func_8AB00B98(D_8AB167AC, -1U);
    D_8AB11D00 = func_8AC06D8C(D_8AB167A0, 0x6D657373);
    D_8AB11D00->status &= 0xFFFE;
    UiNode_SetCallback(D_8AB11D00, TextLabel_DrawCallback, D_8AB126A8);
    func_8AB00B98(D_8AB11D00, -1U);
    D_8AB168B0 = func_8AC06D8C(D_8AB167A0, 0x70696331);
    D_8AB168B4 = func_8AC06D8C(D_8AB167A0, 0x70696332);
    D_8AB168B8 = func_8AC06D8C(D_8AB167A0, 0x70696333);
    D_8AB168BC = func_8AC06D8C(D_8AB167A0, 0x70696334);
    D_8AB168C0 = func_8AC06D8C(D_8AB167A0, 0x70636E31);
    D_8AB168C4 = func_8AC06D8C(D_8AB167A0, 0x70636E32);
    D_8AB168C8 = func_8AC06D8C(D_8AB167A0, 0x70636E33);
    D_8AB168CC = func_8AC06D8C(D_8AB167A0, 0x70636E34);
    D_8AB16964 = func_8AC06D8C(D_8AB167A0, 0x676F6F6F);
    D_8AB16954 = func_8AC06D8C(D_8AB167A0, 0x63646E62);
    UiNode_SetCallback(D_8AB16954, func_8AB05A6C, NULL);
    D_8AB1695C = func_8AC06D8C(D_8AB167A0, 0x666B6931);
    D_8AB1695C->status &= 0xFFFD;
    D_8AB16960 = func_8AC06D8C(D_8AB167A0, 0x666B6932) /* PORT: extra arguments dropped */;
    D_8AB16A08 = func_8AC06D8C(D_8AB167A0, 0x57503030);
    D_8AB16A0C = func_8AC06D8C(D_8AB167A0, 0x57503031);
    D_8AB16A10 = func_8AC06D8C(D_8AB167A0, 0x57503032);
    D_8AB16960->status |= 2;
    a2 = D_8AB16A0C;
    a2->status |= 2;
    a3 = D_8AB16A10;
    (a3)->status |= 2;
    D_8AB16968 = func_8AC06D8C(D_8AB167A0, 0x7175736E) /* PORT: extra arguments dropped */;
    D_8AB16968->status &= 0xFFFD;
    D_8AB169F8 = func_8AC06D8C(D_8AB167A0, 0x73656E31) /* PORT: extra arguments dropped */;
    UiNode_SetCallback(D_8AB169F8, func_8AC0444C, NULL);
    D_8AB169FC = func_8AC06D8C(D_8AB167A0, 0x73656E32);
    D_8AB16A00 = func_8AC06D8C(D_8AB167A0, 0x73656E33);
    D_8AB16A04 = func_8AC06D8C(D_8AB167A0, 0x73656E34);
    // PORT: the N64 stepped a pointer over the consecutive globals D_8AB169FC..D_8AB16A04; they are separate on the host
    UiNode_SetCallback(D_8AB169FC, func_8AC0456C, NULL);
    UiNode_SetCallback(D_8AB16A00, func_8AC0456C, NULL);
    UiNode_SetCallback(D_8AB16A04, func_8AC0456C, NULL);
    D_8AB16970 = func_8AC06D8C(D_8AB167A0, 0x6D6F6A30);
    UiColor_Set(UI_IMAGE(D_8AB16970)->primColor, 0xFF);
    UiColor_Set(UI_IMAGE(D_8AB16970)->envColor, 0xFF);
    D_8AB16974 = func_8AC06D8C(D_8AB167A0, 0x6D6F6A31);
    UiColor_Set(UI_IMAGE(D_8AB16974)->primColor, 0xFF);
    UiColor_Set(UI_IMAGE(D_8AB16974)->envColor, 0xFF);
    switch ((u32)(*(u16 *)D_8AB11D0C)) {
    case 1:
        UI_IMAGE(D_8AB16974)->entry = 1;
        break;
    case 2:
        UI_IMAGE(D_8AB16974)->entry = 2;
        break;
    case 3:
        UI_IMAGE(D_8AB16974)->entry = 3;
        break;
    }
    D_8AB168D0 = func_8AC06D8C(D_8AB167A0, 0x61627531);
    func_8AC05E40(D_8AB167A0, 0x61627531, D_8AB168D8);
    func_8AC06400(D_8AB168D8, D_8AB168D0);
    func_8AC00DF4(D_8AB167A0);
    D_8AB1696C = func_8AC06D8C(D_8AB167A0, 0x70617070);
    UiNode_SetCallback(D_8AB1696C, func_8AC03D24, NULL);
    UiColor_Set(UI_IMAGE(D_8AB1696C)->primColor, -0x2301);
    UiColor_Set(UI_IMAGE(D_8AB1696C)->envColor, 0xFF);
    D_8AB16978 = func_8AC06D8C(D_8AB167A0, 0x73636F72);
    func_8AC05E40(D_8AB167A0, 0x73636F72, D_8AB16980);
    func_8AC06400(D_8AB16980, D_8AB16978);
    UiColor_Set(&D_8AB16980[0].colR, 0xFF0000C8); // PORT: was a u32 store at D_8AB169EC, the same bytes
    D_8AB16978->status &= 0xFFFE;
    D_8AB168B0->status &= 0xFFFD;
    D_8AB168B4->status &= 0xFFFD;
    D_8AB168B8->status &= 0xFFFD;
    D_8AB168BC->status &= 0xFFFD;
    D_8AB168C0->status &= 0xFFFD;
    D_8AB168C4->status &= 0xFFFD;
    D_8AB168C8->status &= 0xFFFD;
    D_8AB168CC->status &= 0xFFFD;
    (*ap)->status &= 0xFFFE;
    (*ap)->status &= 0xFFFD;
    D_8AB11D00->status &= 0xFFFE;
    D_8AB12690 = 1;
    return D_8AB167A0;
}

void func_8AB06270(F43_49A8State *arg0, u16 arg1) {
    f32 *temp;
    f32 scale;
    f32 offset;
    arg1 <<= 12;
    temp = (f32 *)D_80088E50 + (arg1 >> 4);
    scale = 0.1f;
    offset = 1.4f;
    arg0->scaleX = *temp * scale + offset;
    arg0->scaleY = *temp * scale + offset;
}

s32 func_8AB062C4(s32 arg0) {
 switch (arg0) {
case 2: arg0 = func_8AB06650(1); break;
case 3: arg0 = func_8AB066B4(1); break;
case 4: arg0 = func_8AB06718(1); break;
case 5: arg0 = func_8AB0683C(1); break;
case 6: arg0 = func_8AB0699C(1); break;
case 7: arg0 = func_8AB06AE8(1); break;
case 8: arg0 = func_8AB06D78(1); break;
case 9: arg0 = func_8AB07128(1); break;
case 11: arg0 = func_8AB072EC(1); break;
case 10: arg0 = func_8AB072E4(1); break;
case 12: arg0 = func_8AB073F4(1); break;
case 13: arg0 = func_8AB07538(1); break;
case 14: arg0 = func_8AB07A34(1); break;
case 15: arg0 = func_8AB07C34(1); break;
case 16: arg0 = func_8AB07DC4(1); break;
case 17: arg0 = func_8AB07E6C(1); break;
case 18: arg0 = func_8AB07F80(1); break;
 }
 switch (arg0) {
 case 4:
   if (D_80087200->buttonsPressed & 0x4000) {
      func_8AB05A00();
      arg0 = func_8AB066B4(0);
      func_8AB00B78(3);
   }
   break;
 case 7: case 8:
   if (D_80087200->buttonsPressed & 0x4000) {
      func_8AB05A00();
      arg0 = func_8AB07F80(0);
      func_8AB00B78(3);
   }
   break;
 }
 func_8AB06270(D_8AB16980, D_8AB1268E);
 return arg0;
}

void func_8AB064C4(s32 arg0) {
    D_8AB16958 = arg0;
    func_8AC00F04(D_8AB11D08);
    UiTree_Draw(D_8AB167A0);
    switch (arg0) {
    case 2:
        func_8AB06650(2);
        return;
    case 3:
        func_8AB066B4(2);
        return;
    case 4:
        func_8AB06718(2);
        return;
    case 5:
        func_8AB0683C(2);
        return;
    case 6:
        func_8AB0699C(2);
        return;
    case 7:
        func_8AB06AE8(2);
        return;
    case 8:
        func_8AB06D78(2);
        return;
    case 9:
        func_8AB07128(2);
        return;
    case 11:
        func_8AB072EC(2);
        return;
    case 10:
        func_8AB072E4(2);
        return;
    case 12:
        func_8AB073F4(2);
        return;
    case 13:
        func_8AB07538(2);
        return;
    case 14:
        func_8AB07A34(2);
        return;
    case 15:
        func_8AB07C34(2);
        return;
    case 16:
        func_8AB07DC4(2);
        return;
    case 17:
        func_8AB07E6C(2);
        return;
    case 18:
        func_8AB07F80(2);
        return;
    }
}
s32 func_8AB06630(void) {
    return func_8AB06650(0);
}

s32 func_8AB06650(s32 arg0) { s32 result = 2; switch (arg0) { case 0: func_8AB04AE4(); break; case 1: if (StageContext_GetFadeMode() == 0) result = func_8AB06718(0); break; } return result; }

s32 func_8AB066B4(s32 arg0) { s32 result = 3; switch (arg0) { case 0: StageFade_StartFromTransparent(5); break; case 1: if (StageContext_GetFadeMode() == 1) result = 0; break; } return result; }


extern void func_8AB00B78(s32);
s32 func_8AB06718(s32 arg0) {
    s32 result = 4;
    s32 buttons;

    switch (arg0) {
    case 0:
        Text_FormatString(D_8AB126A8, 256, 57, 361);
        D_8AB11D00->status |= 1;
        func_8AC06400(D_8AB168D8, D_8AB168D0);
        func_8AC06400(D_8AB16980, D_8AB16978);
        D_8AB168D0->status |= 1;
        break;
    case 1:
        func_8AC063AC(D_8AB168D8, D_8AB1268E);
        buttons = D_80087200->buttonsPressed;
        if (buttons & 0x8000) {
            D_8AB168D0->status &= ~1;
            result = func_8AB0683C(0);
            func_8AB00B78(194);
        } else if (buttons & 0x4000) {
            func_8AB05A00();
            result = func_8AB066B4(0);
            func_8AB00B78(3);
        }
        break;
    }
    return result;
}

extern void func_87F005F0(f32, f32);
extern void func_87F006BC(void);
extern u32 func_87F006AC(void);
extern void Audio_PlayMusic(s32);
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void Audio_FadeOutMusic(s32);
s32 func_8AB0683C(s32 arg0) {
    s32 result = 5;
    s16 temp_v0;
    switch (arg0) {
    case 0:
        func_87F005F0((f32)(D_8AB16964->x - 0x140), (f32)(0xF0 - D_8AB16964->y));
        Text_FormatString(D_8AB126A8, 0x100, 0x39, 0x166);
        D_8AB16950 = 3;
        Audio_FadeOutMusic(0x5A);
        break;
    case 1:
        func_87F006BC();
        temp_v0 = func_87F006AC();
        switch (temp_v0) {
        case 1:
            func_8AB00BA4(0x64, D_8AB16950, 0);
            D_8AB16950 -= 1;
            break;
        case 2:
            func_8AB00BA4(0x64, D_8AB16950, 0);
            Audio_PlayMusic(0x14);
            D_8AB16950 -= 1;
            break;
        case 3:
            result = func_8AB0699C(0);
            break;
        }
        break;
    case 2:
        Geo_RenderRootNode(D_8AB16A14);
        break;
    }
    return result;
}

extern void func_8004C594(s32, s32);
s32 func_8AB0699C(s32 arg0) {
    s32 result;
    s16 *counter;

    counter = &D_8AB16A1C;
    result = 6;
    switch (arg0) {
    case 0:
        func_8AB00BA4(0x10006, 0, 0);
        *counter = 0;
        if (D_8AB12694 > 0) {
            D_8AB11D00->status |= 1;
            func_8004C594(2, D_8AB12694 + 1);
            if (D_8AB12694 < 9) {
                Text_FormatString(D_8AB126A8, 256, 57, func_8AB023EC(9) + 377);
            } else {
                Text_FormatString(D_8AB126A8, 256, 57, 386);
            }
        } else {
            D_8AB11D00->status &= ~1;
        }
        func_8AB04AE4();
        D_8AB167AC->status &= ~1;
        break;
    case 1:
        *counter += 1;
        if (*counter >= 45) {
            result = func_8AB06AE8(0);
        }
        break;
    }
    return result;
}

extern void func_8004C594(s32, s32);

// The walker's register colour depends on this fragment file's
// `extern void *Text_FormatString(void *, s32, s32, s32);` declaration at line 86.
// With a void return type, Text_FormatString's result temp does not occupy v0 and
// the case 1 walker's cursor and byte registers swap (13 rows).
// The return type is int, not s32, to agree with the implicit int prototype the
// caller func_8AB0699C uses at line 199 of the fragment file.

int func_8AB06AE8(s32 arg0) {
    s32 result = 7;
    s32 i;
    u8 *cursor;
    u8 *last;
    s16 *counter;
    s16 t;

    counter = &D_8AB16A1E;
    switch (arg0) {
    case 0:
        func_8AB03394();
        TextChoice_ShuffleAndRefresh();
        D_8AB16A20 = 0;
        // Line count reset: retail stores it as `addiu a2,zero,1` + `sh a2,%lo(D_8AB16A1E)`.
        // The value goes through the same s16 local as the case 1 loop bound, so one
        // register (a2) holds the count in both cases.
        t = D_8AB16A20 + 1;
        // The store sits in the argument list: as a separate statement IDO emits the
        // `sh` after `addiu a0,%lo(D_8AB167B0)`, the reverse of retail's order.
        _bzero(&D_8AB167B0, (D_8AB16A1E = t, 0x100));
        D_8AB16968->status |= 2;
        // D_8AB1267C/680/684 are the four consecutive slot pointers starting at
        // D_8AB12678; the loop keeps them in one ring in ugen.
        for (i = 0; i < 4; i++) {
            D_8AB12678[i]->status |= 1;
        }
        D_8AB167AC->status |= 1;
        D_8AB11D00->status &= ~1;
        func_8AB04AE4();
        D_8AB16960->status |= 2;
        D_8AB16A0C->status |= 2;
        D_8AB16A10->status |= 2;
        func_8004C594(2, D_8AB12694 + 1);
        break;
    case 1:
        Text_FormatString(D_8AB167B0, 256, UI_TEXT(D_8AB11D00)->archive, UI_TEXT(D_8AB11D00)->entry);
        cursor = D_8AB167B0;
        t = D_8AB16A1E;
        for (i = 0; i < t; i++) {
            last = cursor;
            if (*cursor == 0) {
                D_8AB16A20 = 1;
                break;
            }
            if (*cursor == 10) {
                cursor++;
            } else if ((*cursor & 0x80) == 0) {
                cursor++;
            } else {
                cursor += 2;
            }
        }
        *cursor = 0;
        if ((D_8AB1268C & 1) == 0) {
            if (HAL_Strcmp((s8 *)last, D_8AB11264) == 0) {
                func_8AB00BA4(0x1000D, 0, 0);
            } else {
                func_8AB00BA4(0x1000C, 0, 0);
            }
            // Through the s16 local so the store keeps retail's `sll a2,a2,16` /
            // `sra a2,a2,16` truncation pair.
            t = *counter + 1;
            *counter = t;
        }
        if (D_8AB16A20 == 1) {
            result = func_8AB06D78(0);
        }
        break;
    case 2:
        break;
    }
    return result;
}

/* mkdraft:func_8AB06D78 begin */
#ifndef M2C_FIELD /* mkdraft: m2c --valid-syntax helpers */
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
/* mkdraft:func_8AB07F80 end */
#endif

s32 func_8AB07128(M2C_UNK);                         /* extern */

s32 func_8AB06D78(s32 arg0) {
    u16 temp_v0;
    s32 sp20;
    s16 sp1E_arr[2];
    QuizPlayerRow *var_v0;
    QuizPlayerRow *end;
    s16 level;
    s32 changed;

    sp20 = 8;
    switch (arg0) {                                 /* irregular */
    case 2:
        break;
    case 0:
        TextPanels_UpdateVisibility();
        D_8AB1269C = 0x14;
        D_8AB16A24 = 0;
        D_8AB16960->status = (u16) (D_8AB16960->status & 0xFFFD);
        D_8AB16A0C->status = (u16) (D_8AB16A0C->status & 0xFFFD);
        D_8AB16A10->status = (u16) (D_8AB16A10->status & 0xFFFD);
        break;
    case 1:
        sp1E_arr[1] = 0;
        func_8AB01728();
        temp_v0 = D_80087200->buttonsPressed;
        if (temp_v0 & 8) {
            if (D_8AB1269A == 0) {
                TextRow_SetOrangeState(0);
            } else {
                func_8AB03DFC(0, 0);
            }
            sp1E_arr[1] = 1;
            func_8AB00B98(*D_8AB12668, 0xFFFF00FFU);
        } else if (temp_v0 & 1) {
            if (D_8AB1269A == 1) {
                TextRow_SetOrangeState(0);
            } else {
                func_8AB03DFC(0, 1);
            }
            sp1E_arr[1] = 1;
            func_8AB00B98(D_8AB1266C, 0xFFFF00FFU);
        } else if (temp_v0 & 4) {
            if (D_8AB1269A == 2) {
                TextRow_SetOrangeState(0);
            } else {
                func_8AB03DFC(0, 2);
            }
            sp1E_arr[1] = 1;
            func_8AB00B98(D_8AB12670, 0xFFFF00FFU);
        } else if (temp_v0 & 2) {
            if (D_8AB1269A == 3) {
                TextRow_SetOrangeState(0);
            } else {
                func_8AB03DFC(0, 3);
            }
            sp1E_arr[1] = 1;
            func_8AB00B98(D_8AB12674, 0xFFFF00FFU);
        }
        TextHighlight_AnimateScales();
        func_8AB04038();
#ifdef VERSION_JP
        if (((s32) D_8AB16A24 % (s32) (60 / 4)) == 0) {
#else
        if (((s32) D_8AB16A24 % (s32) (Display_GetRefreshRate() / 4)) == 0) {
#endif
            D_8AB1269C -= 1;
            if (D_8AB1269C < 0) {
                D_8AB1269C = 0;
                // FAKE: both assignments must share one source line, which ties the two
                // loop-preheader address chains in as1's line-number ordering; diff score 30
                // without it.
                var_v0 = D_8AB12CB0, end = D_8AB12CB0 + 4; // PORT: the N64 ends at D_8AB12F00, just past the rows
                do {
                    if (var_v0->unk_04 == 0) {
                        var_v0->unk_04 = 2;
                    }
                    var_v0++;
                } while (var_v0 != end);
                changed = (sp1E_arr[1] == 0);
                sp1E_arr[1] = 1;
                if (changed) {
                    func_8AB00BA4(0x65, 0, 0);
                }
            }
        }
#ifdef VERSION_JP
        if (((s32) D_8AB16A24 % (s32) ((60 / 4) * 2)) == 0) {
#else
        if (((s32) D_8AB16A24 % (s32) ((Display_GetRefreshRate() / 4) * 2)) == 0) {
#endif
            level = D_8AB1269C / 2 + 1;
            if (sp1E_arr[1] == 0) {
                func_8AB00BA4(0x65, level, 0);
            }
        }
        if (sp1E_arr[1] == 1) {
            sp20 = func_8AB07128(0);
        }
        D_8AB16A24 += 1;
        break;
    }
    return sp20;
}
/* mkdraft:func_8AB06D78 end */

/* mkdraft:func_8AB07128 begin */
extern s16 D_8AB11210[][3];

s32 func_8AB07128(s32 arg0) {
    s16 *counter = &D_8AB16A28;
    s32 result = 9;
    UiNode **ptr;

    switch (arg0) {
    case 0:
        *counter = 0;
        ptr = &D_8AB12CB0[0].node; // PORT: N64 D_8AB12CB0[0].node, D_8AB12CB0[1].node, D_8AB12CB0[2].node, D_8AB12CB0[3].node
        if (*ptr != NULL) {
            (*ptr)->status |= 1;
        }
        ptr = &D_8AB12CB0[1].node;
        if (*ptr != NULL) {
            (*ptr)->status |= 1;
        }
        ptr = &D_8AB12CB0[2].node;
        if (*ptr != NULL) {
            (*ptr)->status |= 1;
        }
        ptr = &D_8AB12CB0[3].node;
        if (*ptr != NULL) {
            (*ptr)->status |= 1;
        }
        if (D_8AB12CB0[0].unk_04 == 1U) {
            UiColor_Set(&D_8AB12CB0[0].sprite.colR, 0xFF500080);
            D_8AB12CB0[0].sprite.node.entry = 0;
        } else {
            UiColor_Set(&D_8AB12CB0[0].sprite.colR, 0x1E82FF80);
            D_8AB12CB0[0].sprite.node.entry = 1;
        }
        // 10-row history of 6-byte rows; each row's first field stores the mode read above.
        D_8AB11210[D_8AB12694 % 10][0] = D_8AB12CB0[0].unk_04;
        D_8AB16960->status |= 2;
        ptr = &D_8AB16A0C;
        (*ptr)->status |= 2;
        ptr = &D_8AB16A10;
        (*ptr)->status |= 2;
        break;
    case 1:
        *counter += 1;
        TextHighlight_AnimateScales();
        if (*counter == 15) {
            func_8AB00BA4(102, 0, 0);
        }
        if (*counter >= 31) {
            result = func_8AB072EC(0);
        }
        break;
    case 2:
        break;
    }
    return result;
}
/* mkdraft:func_8AB07128 end */

s32 func_8AB072E4(void) {
    return 0xA;
}

extern void TextHighlight_AnimateScales(void);
s32 func_8AB072EC(s32 arg0)
{
    s32 result;
    UiNode **ptr;
    UiNode **end;
    s16 step;

    step = 1;
    result = 0xB;
    switch (arg0) {
        case 0:
            D_8AB16A2A = 0;
            func_8AB01FBC();
            break;
        case 1:
            D_8AB16A2A += step;
            TextHighlight_AnimateScales();
            end = D_8AB12678;
            if (D_8AB16A2A >= 0xB) {
                ptr = D_8AB12668;
                do {
                    func_8AB00B98(*ptr, -1U);
                    ptr++;
                } while (ptr != end);
#ifdef VERSION_JP
                D_8AB12694 += 1;
#endif
                if (D_8AB1269E == 0) {
#ifdef VERSION_JP
                    if (D_8AB12694 >= 0x112) {
                        D_8AB12694 = 0;
                    }
#endif
                    result = func_8AB0699C(0);
                } else {
#ifndef VERSION_JP
                    D_8AB12694 += 1;
#endif
                    if (D_8AB12694 >= 0xA) {
                        result = func_8AB073F4(0);
                    } else {
                        result = func_8AB0699C(0);
                    }
                }
            }
            break;
    }
    return result;
}

s32 func_8AB073F4(s32 arg0) {
    s16 *counter = &D_8AB16A2C;
    s32 result = 12;
    s32 i;

    switch (arg0) {
    case 0:
        *counter = 0;
        D_8AB11D00->status |= 1;
        func_8AB04AE4();
        Text_FormatString(D_8AB126A8, 256, 57, 389);
        D_8AB167AC->status &= ~1;
        for (i = 0; i < 4; i++) {
            D_8AB12678[i]->status &= ~1;
        }
        D_8AB16968->status &= ~2;
        func_8AB00BA4(65550, 0, 0);
        Audio_FadeOutMusic(40);
        break;
    case 1:
        *counter += 1;
        TextHighlight_AnimateScales();
        if (*counter >= 61) {
            result = func_8AB07538(0);
        }
        break;
    }
    return result;
}

extern s16 D_8AB11210[][3];
s32 func_8AB07538(s32 arg0) {
    // PORT: the decomp's static D_8AB169A6 is the picture number of the score sprite (D_8AB16980.node.entry).
    // As a separate variable here it left the score on its first picture, "100".
    static s16 D_8AB16A2E;
    static s16 D_8AB16A30;
    s32 i;
    s32 result;
    s32 val;

    result = 0xD;
    val = D_8AB12CB0[0].unk_02;
    switch (arg0) {
    case 0:
        D_8AB16A2E = 0;
        D_8AB16A30 = 0;
        func_8AB00BA4(0x1000F, 0, 0);
        Text_FormatString(D_8AB126A8, 0x100, 0x39, 0x184);
        switch (val) {
        case 0:
            D_8AB16980[0].node.entry = 0;
            break;
        case 10:
            D_8AB16980[0].node.entry = 1;
            break;
        default:
            D_8AB16980[0].node.entry = val + 1;
            break;
        }
        if (D_8AB12CB0[0].unk_02 >= 8) {
            for (i = 0; i < 10; i++) {
                ((s8 *)D_8AB11D0C)[i + 4] = -1;
            }
        } else {
            D_8AB11D0C[0x16] = D_8AB11D0C[3];
            for (i = 0; i < 10; i++) {
                if (D_8AB11210[i % 10][0] == 1) {
                    ((s8 *)D_8AB11D0C)[i + 4] = -1;
                }
            }
        }
        break;
    case 1:
        D_8AB16A2E++;
        if (D_8AB16A2E % 15 == 0) {
            D_8AB16A30 = D_8AB16A2E / 15;
            if (D_8AB16A30 < 10) {
                func_8AB00BA4(0x10011, 0, 0);
            } else if (D_8AB16A30 == 10) {
                func_8AB00BA4(0x10010, 0, 0);
                D_8AB16978->status |= 1;
            }
            if (D_8AB16A30 > 10) {
                D_8AB16A30 = 10;
            }
        }
        if (D_8AB16A2E > 0xB4) {
            if (D_8AB12CB0[0].unk_02 >= 8) {
                result = func_8AB07A34(0);
            } else {
                result = func_8AB07DC4(0);
            }
        }
        break;
    case 2:
        // PORT: the x and y of each mark still have the ROM's byte order; the result in column 0 is written at run time.
        for (i = 0; i < D_8AB16A30; i++) {
            if (D_8AB11210[i % 10][0] == 1) {
                func_8AB00FF8(Port_ReadBE16(&D_8AB11210[i % 10][1]), Port_ReadBE16(&D_8AB11210[i % 10][2]));
            } else {
                func_8AB01140(Port_ReadBE16(&D_8AB11210[i % 10][1]), Port_ReadBE16(&D_8AB11210[i % 10][2]));
            }
        }
        break;
    }
    return result;
}

/* mkdraft:func_8AB07A34 begin */
extern u16 func_8AB023EC();
extern void Audio_PlayMusic(s32);
extern void Save_SetAcademySectionClearFlag(s32, s32);

s32 func_8AB07A34(s32 arg0) {
    static s16 D_8AB16A32;
    s32 result = 0xE;
    s16 x;
    s16 value;
    s16 *counter = &D_8AB16A32;
    u8 color[3];
    s32 count = 3;
    typedef struct { u8 a, b, c; } Color;

    switch (arg0) {
    case 0:
        Text_FormatString(D_8AB126A8, (*(volatile s16 *)counter = 0) + 0x100, 0x39, 9); // FAKE: volatile store-in-argument reproduces retail's lui a0 / lui at / sh / addiu a0 order
        Audio_PlayMusic(0x4A);
        switch (*(u16 *)D_8AB11D0C) {
        case 1:
            Save_SetAcademySectionClearFlag(3, 1);
            break;
        case 2:
            Save_SetAcademySectionClearFlag(4, 1);
            break;
        case 3:
            Save_SetAcademySectionClearFlag(5, 1);
            break;
        }
        break;
    case 1:
        value = *counter + 1;
        *counter = value;
        if (value >= 0x97) {
            result = func_8AB07C34(0);
        }
        value = *counter;
        if (value % 5 == 0) {
            *counter = value;
            if (value < 0x78) {
                *(Color *)color = *(Color *)(D_8AB1126C + (guRandom() % count) * count);
                x = func_8AB023EC(0x50) - 0x28;
                if (func_8AC07AF4(x + 0x122, (s16)(func_8AB023EC(0x3C) - 0x1E) + 0xD2, D_8AB11268, color) != 0) {
                    Audio_PlayCue(0xCF);
                }
            }
        }
        break;
    case 2:
        func_8AC075A8();
        break;
    }
    return result;
}
/* mkdraft:func_8AB07A34 end */

/* mkdraft:func_8AB07C34 begin */
s32 func_8AB066B4(s32 arg0);
u8 Save_GetAcademySectionClearFlag(s32);

extern void func_8AB00B78(s32);
extern void Audio_PlayMusic(s32);
s32 func_8AB07C34(s32 arg0) {
    static s16 timer;
    s32 result = 0xF;
    s32 elapsed;
    s32 message;
    UiNode *node;

    switch (arg0) {
    case 0:
        timer = 0;
        if (Save_GetAcademySectionClearFlag(2) == 1 && Save_GetAcademySectionClearFlag(5) == 1) {
            message = 0xE;
        } else if (Save_GetAcademySectionClearFlag(5) == 1) {
            message = 0xD;
        } else if (Save_GetAcademySectionClearFlag(1) == 1 && Save_GetAcademySectionClearFlag(4) == 1) {
            message = 0xC;
        } else {
            message = 0xB;
        }
        Text_FormatString(D_8AB126A8, 0x100, 0x39, message);
        func_8AC06400(D_8AB168D8, D_8AB168D0);
        Audio_PlayMusic(7);
        break;
    case 1:
        timer += 1;
        elapsed = timer;
        if (elapsed >= 31) {
            D_8AB168D0->status |= 1;
            timer = 30;
            func_8AC063AC(D_8AB168D8, D_8AB1268E);
            if (D_80087200->buttonsPressed & 0x8000) {
                node = D_8AB168D0;
                node->status &= 0xFFFE;
                result = func_8AB066B4(0);
                func_8AB00B78(0xC2);
            }
        }
        break;
    }
    return result;
}
/* mkdraft:func_8AB07C34 end */

extern void Audio_PlayMusic(s32);
s32 func_8AB07DC4(s32 arg0)
{
    static s16 timer;
    s32 result;
    int new_var;
    new_var = 1;
    result = 0x10;
    switch (arg0)
    {
        case 0:
            timer = 0;
            Text_FormatString(D_8AB126A8, 0x100, 0x39, 0x183);
            Audio_PlayMusic(0x4B);
            break;
        case 1:
            timer += new_var;
            if ((((u32) Audio_GetPlayingNoteCount()) < 2U) && (timer >= 0x3D))
            {
                result = func_8AB07E6C(0);
            }
            break;
    }
    return result;
}

/* mkdraft:func_8AB07E6C begin */

extern void func_8AB00B78(s32);
extern void Audio_PlayMusic(s32);

s32 func_8AB066B4(s32 arg0);
s32 func_8AB07E6C(s32 arg0) {
    static s16 timer;
    s32 result = 0x11;
    s32 elapsed;
    UiNode *node;

    switch (arg0) {
    case 0:
        timer = 0;
        Text_FormatString(D_8AB126A8, 0x100, 0x39, 6);
        func_8AC06400(D_8AB168D8, D_8AB168D0);
        Audio_PlayMusic(7);
        break;
    case 1:
        timer += 1;
        elapsed = timer;
        if (elapsed >= 31) {
            D_8AB168D0->status |= 1;
            timer = 30;
            func_8AC063AC(D_8AB168D8, D_8AB1268E);
            if (D_80087200->buttonsPressed & 0x8000) {
                node = D_8AB168D0;
                node->status &= 0xFFFE;
                result = func_8AB066B4(0);
                func_8AB00B78(0xC2);
            }
        }
        break;
    }
    return result;
}
/* mkdraft:func_8AB07E6C end */

/* mkdraft:func_8AB07F80 begin */

s32 func_8AB07F80(s32 arg0) {
    s16 *D_8AB16A3A_ptr = &D_8AB16A3A;
    s32 result;
    UiNode *ptr;

    result = 0x12;
    switch (arg0) {
    case 0:
        (*D_8AB16A3A_ptr) = 0;
        func_8AB05A00();
        D_8AB167AC->status &= 0xFFFE;
        Text_FormatString(D_8AB126A8, 0x100, 0x3A, 0x24);
        D_8AB11D00->status |= 1;
        func_8AB04AE4();
        D_8AB16960->status |= 2;
        D_8AB16A0C->status |= 2;
        ptr = D_8AB16A10;
        (ptr)->status |= 2;
        func_8AB00BA4(0x66, 0, 0);
        Audio_PlayMusic(7);
        break;
    case 1:
        (*D_8AB16A3A_ptr) += 1;
        if ((*D_8AB16A3A_ptr) >= 0x1F) {
            (*D_8AB16A3A_ptr) = 0x1E;
            result = func_8AB066B4(0);
        }
        break;
    }
    return result;
}
/* mkdraft:func_8AB07F80 end */
