#include "global.h"
#include "fragment30_globals.h"
void func_88002720(s16 *arg0, u16 arg1, F29TextMask *arg2); // PORT: as defined in fragment29_168330.c
#include "fragment31.h"
#include "35D40.h"
#include "36300.h"
#include "3E40.h"
#include "44E70.h"
#include "47580.h"
#include "4AC10.h"
#include "641E0.h"
#include "74020.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "3280.h"
#include "controller.h"
#include "fragment30_globals.h"
extern void _bzero(void *, s32);
extern void _bzero(void *, s32);

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: a real prototype: with the unprototyped declaration the int 0 for `cancel` was passed in a 4-byte stack slot (Apple
// arm64 packs stack arguments) and the callee read a pointer with garbage in its upper half.
void LabPC_OpenMessageDialog(s8 *, s16, s16, s32, u8, u8, u8, u8, u8, s32 *, s32 *, s32 *, void (*)(void));
// PORT: main_pool_pop_state is declared in main_pool.h



extern void Input_SetRepeatController(void *);



void func_882243C0(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_882243E8(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B4 = 1;
    Util_Free(D_88234860);
}

extern void func_88004990(u8, s32);
void func_88224424(void) {
    func_88004990(**(u8 **)((u8 *)D_88234860 + 0x144), 0); // PORT: window pointer moved out of the N64 +0 slot (8 bytes overlapped the record at +4)
    D_880068B8 = 1;
}

s32 func_8822445C(void) {
    typedef struct {
        u8 pad[0x36];
        u8 slots[4];
    } LookupRecord;
    s32 result;
    u8 i;

    result = 0;
    for (i = 0; i < 4; i++) {
        if (((LookupRecord *)D_88234860)->slots[i] == 0) {
            break;
        }
    }
    if (i == 4) {
        result = 1;
    }
    return result;
}

s32 func_882244B0(u8 arg0) {
    s32 result = 0;
    u8 i;
    for (i = 0; i < 4; i++) {
        if (arg0 == *((u8 *)D_88234860 + i + 0x36)) {
            result = 1;
            break;
        }
    }
    return result;
}

extern void func_880022B4(void *arg0, s16 arg1, s32 arg2);// PORT: as defined in game/src/fragments/pokemon_lab_support/fragment29_167940.c
void func_882244F8(s32 arg0) {
    (*(s32 *)((u8 *)(D_88234860) + (0x30))) = arg0;
    if (arg0 != 0) {
        func_880022B4(D_88234860 + 4, 0xF00, 0);
        return;
    }
    func_880022B4(D_88234860 + 4, 0xF00, 1);
}

extern void Input_SetRepeatController(void *);

void func_88224554(void) {
    u8 i;
    u8 value;
    u8 cleared;

    value = ((Func88224554StateV2 *)D_88234860)->choices[((Func88224554StateV2 *)D_88234860)->cursor];
    cleared = 0;
    Input_SetRepeatController(D_80087200);
    func_882244F8(1);
    if (value != ((Func88224554StateV2 *)D_88234860)->assigned[((Func88224554StateV2 *)D_88234860)->slot]) {
        Audio_PlayCue(0x47);
        ((Func88224554StateV2 *)D_88234860)->assigned[((Func88224554StateV2 *)D_88234860)->slot] = value;
    } else {
        Audio_PlayCue(0x48);
        ((Func88224554StateV2 *)D_88234860)->assigned[((Func88224554StateV2 *)D_88234860)->slot] = 0;
        cleared = 1;
    }
    for (i = 0; i < 4; i++) {
        if (value != ((Func88224554StateV2 *)D_88234860)->assigned[i]) {
            continue;
        }
        if (i == ((Func88224554StateV2 *)D_88234860)->slot) {
            continue;
        }
        ((Func88224554StateV2 *)D_88234860)->assigned[i] = 0;
    }
    if (func_8822445C()) {
        ((Func88224554StateV2 *)D_88234860)->slot = 4;
    } else if (cleared == 0) {
        ((Func88224554StateV2 *)D_88234860)->slot++;
    }
}

extern u8 D_88234758[];
extern u8 D_88234761[];

s32 func_88224688(void) {
    u8 *output;
    s32 result;
    s32 index;
    u8 value;

    result = 0;
    output = D_88234761;
    for (index = 0; index < 4; index = (index + 1) & 0xFF) {
        D_88234758[index + 9] = 0;
    }
    for (index = 0; index < 4; index = (index + 1) & 0xFF) {
        value = ((u8 *)D_88234860)[index + 0x36];
        if (value != 0) {
            result = 1;
            *output++ = value;
        }
    }
    return result;
}

/* mkdraft:func_882246FC begin */

extern void func_88001900(void);
extern void func_880020CC(void *);
extern void func_8800225C(void *, s16, s16);
extern s32 func_8821B79C(void);
extern void func_8821C0B0(void);

extern u8 D_88234758[];


void func_882246FC(void) {
    u8 i;
    s32 state_empty;
    s32 buttons;

    if (*(void **)((u8 *)D_88234860 + 0x30) != NULL) {
        buttons = *(u16 *)((u8 *)D_80087200 + 8);
        if (buttons & 0x4000) {
            Audio_PlayCue(72);
            func_88224424();
            return;
        }
        if (buttons & 0x8000) {
            switch (*(s16 *)((u8 *)D_88234860 + 0x34)) {
            case 4:
                Audio_PlayCue(92);
                func_8821C2F4();
                func_8821B980(2, func_88224688());
                func_8821C0B0();
                func_8800225C(D_88006880, 0, 0);
                func_88224424();
                return;
            case 5:
                Audio_PlayCue(311);
                func_8821C2F4();
                for (i = 0; i < 4; i++) {
                    *(u8 *)(D_88234758 + i + 9) = 0;
                }
                func_8821B980(2, 0);
                func_8821C0B0();
                func_8800225C(D_88006880, 0, 0);
                func_88224424();
                return;
            default:
                Audio_PlayCue(71);
                func_88001900();
                func_882244F8(0);
                return;
            }
        }
        // Argument is the sub-record at +4: func_880020CC reads an s16 at its +0
        // and a pointer at its +4, matching the pair stored at 0x4/0x8 of this state.
        //@asm/us/nonmatchings/fragments/29/fragment29_167940/func_880020CC.s
        func_880020CC((u8 *)(D_88234860) + 4);
        if (func_8821B79C()) {
            func_88002720((s16 *)((u8 *)D_88234860 + 0x34), 6, D_88006020);
        } else {
            func_88002720((s16 *)((u8 *)D_88234860 + 0x34), 5, D_88006020);
        }
    } else {
        /* Empty-state test evaluated twice: when the 0x4000 button test below
           falls through, it joins the second copy, which feeds the 0x8000 test. */
        if (((*(s16 *)((u8 *)D_88234860 + 4) == 0) &&
             (*(s32 *)((u8 *)D_88234860 + 8) == 0) && // PORT: 4-byte widget flag (a host pointer read also covered cursor and top)
             (*(s16 *)((u8 *)D_88234860 + 0x26) == 0))) {
            state_empty = 1;
        } else {
            state_empty = 0;
        }
        if (state_empty != 0) {
            if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
                Audio_PlayCue(72);
                func_882244F8(1);
                return;
            }
        }
        if (((*(s16 *)((u8 *)D_88234860 + 4) == 0) &&
             (*(s32 *)((u8 *)D_88234860 + 8) == 0) && // PORT: 4-byte widget flag (a host pointer read also covered cursor and top)
             (*(s16 *)((u8 *)D_88234860 + 0x26) == 0))) {
            state_empty = 1;
        } else {
            state_empty = 0;
        }
        if (state_empty != 0) {
            if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
                func_88224554();
                return;
            }
        }
        func_880020CC((u8 *)(D_88234860) + 4);
    }
}
/* mkdraft:func_882246FC end */






extern void func_880008B0(s16, s16, s16);
extern void func_88002BA0();
extern void Texture_LoadBlock();
extern void Texture_LoadMultiBlock();
extern void func_88002EC0(s16, s16, u16, u16, u8);
extern void func_88000C2C(u16, s16, s16, s16, s16, u16, s16, s16, s16, s16);
extern void Gfx_SetScissorRect();
extern void func_880006BC();
extern void *func_88000510(void *, s8);
extern void func_880006E0();
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c
extern s32 TextureFont_Begin(s32, s32);
extern void TextureFont_SetSpacing();
extern void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char *format, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
// PORT: Text_GetString is declared in port_types.h
extern s16 Envelope_Advance();
extern u8 *func_88000308(u8 *, s16);
extern u8 Move_GetType(u8);
extern s32 *Move_GetName(u8);

// Menu state that D_88234860 points to.

#define MENU ((Menu8822497C *)D_88234860)
#define SET_COMBINE_DEFAULT() gDPSetCombine(D_800D0510++, 0x129A25, 0xFF37FFFF)
#define SET_COMBINE_ALT() gDPSetCombine(D_800D0510++, 0x509AA1, 0x3335FEFF)

void func_8822497C(void) {
    u8 i;
    u8 entry;
    s16 y;
    s16 rowTop;
    s16 rowBottom;
    u8 color[4];
    u8 rows;

    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(US_JP(0xB2, 0xAA), 0x9D, 0x156);
    rows = MENU->scroll == 0 ? 10 : 11;

    // Four slot boxes on the left.
    for (i = 0, y = 0xAA; i < 4; i++, y += 0x26) {
        gDPPipeSync(D_800D0510++);
        if (MENU->unk_030 != 0 || i == MENU->cursor) {
            gDPSetFillColor(D_800D0510++, 0x09A909A9);
        } else {
            gDPSetFillColor(D_800D0510++, 0x39CF39CF);
        }
        gDPFillRectangle(D_800D0510++, US_JP(185, 177), y, US_JP(334, 326), y + 0x19);
    }

    // List rows on the right, clipped to the list window.
    for (i = 0, y = 0xBB - MENU->scroll; i < rows; i++, y += 0x17) {
        rowTop = y;
        rowBottom = y + 0x15;
        if (i == 0) {
            if (y < 0xBB) {
                rowTop = 0xBB;
            }
        } else if (i == 10) {
            if (rowBottom >= 0x1A0) {
                rowBottom = 0x19F;
            }
        }
        gDPPipeSync(D_800D0510++);
        if (func_882244B0(MENU->list[MENU->top + i]) != 0) {
            if (MENU->unk_030 != 0) {
                gDPSetFillColor(D_800D0510++, 0x39D739D7);
            } else {
                gDPSetFillColor(D_800D0510++, 0x2AFF2AFF);
            }
        } else {
            if (MENU->unk_030 != 0) {
                gDPSetFillColor(D_800D0510++, 0x39CF39CF);
            } else {
                gDPSetFillColor(D_800D0510++, 0x09A909A9);
            }
        }
        gDPFillRectangle(D_800D0510++, US_JP(351, 343), rowTop, US_JP(512, 504), rowBottom);
        rowBottom++;
        if (rowBottom < 0x1A0) {
            gDPPipeSync(D_800D0510++);
            if (MENU->unk_030 != 0) {
                gDPSetFillColor(D_800D0510++, 0x63196319);
            } else {
                gDPSetFillColor(D_800D0510++, 0x7D3F7D3F);
            }
            gDPFillRectangle(D_800D0510++, US_JP(351, 343), rowBottom, US_JP(512, 504), rowBottom);
        }
    }

    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(0xFF, 0xFF, 0xFF);
    Texture_LoadBlock(D_8800ECFC);
    Texture_LoadMultiBlock(D_8800ED04, 0x20, 1);
    Texture_LoadMultiBlock(D_8800ECC8, 0x100, 2);
    func_88002EC0(US_JP(0x15C, 0x154), 0xA7, 0xA8, 0x10D, 3);
    for (i = 0, y = 0xA7; i < 4; i++, y += 0x26) {
        func_88002EC0(US_JP(0xB6, 0xAE), y, 0x9C, 0x20, 3);
    }
    for (i = 0, y = 0x141; i < 2; i++, y += 0x24) {
        func_88002EC0(US_JP(0xD8, 0xD0), y, 0x57, 0x1E, 2);
    }
    func_88002EC0(US_JP(0x15F, 0x157), 0xAA, 0xA2, 0x11, 2);
    func_88002EC0(US_JP(0x15F, 0x157), 0x1A0, 0xA2, 0x11, 2);
    // Scroll arrows: up unless at the top, down unless at the end.
    func_88000C2C((MENU->top == 0 && MENU->scroll == 0) ? 0 : 1, US_JP(0x196, 0x18E), 0xAE, US_JP(0x1A8, 0x1A0), 0xAE,
                  (MENU->top == MENU->count - MENU->visible) ? 0 : 1, US_JP(0x1A8, 0x1A0), 0x1A4, US_JP(0x1BC, 0x1B4), 0x1A4);

    Gfx_SetScissorRect(&D_800D0510, 0x15F, 0xBB, 0xA2, 0xE5);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 255, 255, 255, 255);
    TextureFont_Begin(0xEF, 0);
    TextureFont_SetSpacing(1);
    for (i = 0, y = 0xBF - MENU->scroll; i < rows; i++, y += 0x17) {
        TextureFont_Printf(US_JP(0x17E, 0x176), y, 2, "%d", i + MENU->top + 1);
    }
    Font_ResetDrawState();
    func_880006BC(&D_88005FA0);
    func_88000308(color, Envelope_Advance(MENU->envelope));
    // gDPSetPrimColor(color[0], color[1], color[2], 255), with the channels in the order retail ORs them.
    {
        Gfx *g = D_800D0510++;

        g->words.w0 = 0xFA000000;
        g->words.w1 = _SHIFTL(color[1], 16, 8) | _SHIFTL(color[2], 8, 8) | _SHIFTL(color[0], 24, 8) |
                      _SHIFTL(0xFF, 0, 8);
    }
    Font_SetActive(4, 2);
    for (i = 0, y = 0xBE - MENU->scroll; i < rows; i++, y += 0x17) {
        entry = MENU->list[MENU->top + i];
        gDPPipeSync(D_800D0510++);
        func_880006E0(func_88000510(color, Move_GetType(entry)));
        if (entry >= 0xA6) {
            SET_COMBINE_ALT();
        } else {
            SET_COMBINE_DEFAULT();
        }
        Font_DrawString(D_8800687C, US_JP(0x187, 0x17F), y, Move_GetName(entry), 1);
    }
    Gfx_SetScissorRect(&D_800D0510, 0, 0, 0x280, 0x1E0);

    Font_SetActive(4, 1);
    gDPPipeSync(D_800D0510++);
    func_880006E0(&D_88005FA0);
    SET_COMBINE_DEFAULT();
    Font_DrawString(D_8800687C, US_JP(0xB2, 0xAA), 0x87, Text_GetString(0x25, 0x35), 1);
    Font_SetActive(8, 1);
    for (i = 0, y = 0xAD; i < 4; i++, y += 0x26) {
        gDPPipeSync(D_800D0510++);
        if (*((u8 *)D_88234860 + i + 0x36) == 0) {
            func_880006E0(&D_88005FA0);
            SET_COMBINE_DEFAULT();
            Font_DrawAlignedText(US_JP(0x104, 0xFC), y, 1, Text_GetString(0x25, 0x38));
        } else {
            entry = *((u8 *)D_88234860 + i + 0x36);
            func_880006E0(func_88000510(color, Move_GetType(entry)));
            if (entry >= 0xA6) {
                SET_COMBINE_ALT();
            } else {
                SET_COMBINE_DEFAULT();
            }
            Font_DrawAlignedText(US_JP(0x104, 0xFC), y, 1, Move_GetName(entry));
        }
    }
    gDPPipeSync(D_800D0510++);
    func_880006E0(&D_88005FA0);
    SET_COMBINE_DEFAULT();
    for (i = 0, y = 0x146; i < 2; i++, y += 0x24) {
        Font_DrawAlignedText(US_JP(0x103, 0xFB), y, 1, Text_GetString(0x25, i + 0x32));
        if (func_8821B79C() == 0) {
            Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0x64);
        }
    }
    Font_EndDraw();

    // Cursor highlight.
    if (MENU->unk_030 != 0) {
        s16 cursor = MENU->cursor;

        if (cursor >= 4) {
            Ui_DrawGoldCorners(US_JP(0xD3, 0xCB), cursor * 0x24 + 0xAC, 0x61, 0x28);
        } else {
            Ui_DrawGoldCorners(US_JP(0xB1, 0xA9), cursor * 0x26 + 0xA2, 0xA6, 0x2A);
        }
    } else {
        Ui_DrawGoldCorners(US_JP(0x15C, 0x154), MENU->cursorY - 3, 0xA8, 0x1C);
        Ui_DrawSelectionCorners(US_JP(0xB1, 0xA9), MENU->cursor * 0x26 + 0xA2, 0xA6, 0x2A, 0x96, 0x96, 0x5A, 0);
    }
}

#undef MENU
#undef SET_COMBINE_DEFAULT
#undef SET_COMBINE_ALT

// Unreferenced empty strings that follow func_8822497C's "%d" in .rodata.
const char D_882343B4[] = "";
const char D_882343B8[] = "";
const char D_882343BC[] = "";

// PORT: Util_Malloc is declared in port_types.h

extern u8 D_88234758[];

extern s32 func_8800005C(void);
extern void func_88000288(void *arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4, u8 arg5, u8 arg6, u8 arg7);
extern void func_88001C6C(void *arg0, u16 arg1, u8 arg2, s16 arg3, u8 arg4, s16 arg5, s16 arg6, s16 arg7, s16 arg8, s16 arg9, s32 arg10);


void func_882254B8(void)
{
  // FAKE: unused stack words. The two words size the local area to the target
  // frame of 0xA0; without the array the frame is 0x98 (5 differing rows), and
  // pad[1] scores 28 rows.
  s32 pad[2];
  f32 var_fv0;
  f32 var_fv1;
  f32 h[3][2];
  s32 sp74;
  s32 sp70;
  f32 sp6C;
  s32 sp68;
  f32 sp64;
  f32 var_fv0_2;
  f32 rat6;
  f32 rat8;
  s32 temp_s0;
  s32 temp_s0_2;
  s32 temp_s1;
  s32 temp_s2;
  s32 temp_s3;
  u8 var_s0;
  s32 var_s1;
  u8 temp_a0;
  u8 temp_t9;
  u8 temp_v0;
  void *temp_t0;
  D_88234860 = Util_Malloc(0x14C); // PORT: was 0x144; the window pointer (8 bytes) lives at +0x144
    *((void **) (((u8 *) D_88234860) + 0x144)) = (void *) ((u8 *)&D_8800ED50[func_88004804(NULL, 3, 0xA7, 0x7C, 0, 1, 0xDC, 0xDC, 0xB4, &func_882246FC, &func_8822497C, (s32 *) func_882243C0, (s32 *) func_882243E8, 0, 0)]);
    *((s16 *) (((u8 *) (*((void **) (((u8 *) D_88234860) + 0x144)))) + 0x10)) = 0x16F;
      // FAKE: the stores below and the fill loop share one physical source
      // line. Splitting them changes IDO's line-based grouping of statements and
      // swaps addiu v0,v0,0 with move s1,zero (2 extra differing rows).
 var_s1 = 0; *((s16 *) (((u8 *) (*((void **) (((u8 *) D_88234860) + 0x144)))) + 0x12)) = 0x146; D_880068B4 = 0; *((s32 *) (((u8 *) D_88234860) + 0x30)) = 1; *((s16 *) (((u8 *) D_88234860) + 0x34)) = 0; do { *((u8 *) (((u8 *) D_88234860) + var_s1) + 0x36) = *((u8 *) (((u8 *) (&D_88234758[var_s1])) + 9)); var_s1 = (var_s1 + 1) & 0xFF; } while (var_s1 < 4);
      if (func_8800005C() != 0)
      {
        *((u8 *) (((u8 *) D_88234860) + 0x3A)) = 0xA4U;
      }
      else
      {
        *((u8 *) (((u8 *) D_88234860) + 0x3A)) = 0xFAU;
      }
      var_s0 = 0;
      var_s1 = 0;
      if (((s32) (*((u8 *) (((u8 *) D_88234860) + 0x3A)))) > 0)
      {
        do
        {
          // FAKE: both gotos retry the current iteration, matching the target's
          // 0x12c8 back edge. Removing the label and the jumps scores 408 rows.
          loop_7:
          *((u8 *) (((u8 *) (D_88234860 + var_s1)) + 0x3B)) = Move_GetByNameRank(var_s0 + 1);

          if ((*((u8 *) (((u8 *) D_88234860) + 0x3A))) == 0xA4)
          {
            if ((*((u8 *) (((u8 *) (&((u8 *) D_88234860)[var_s1])) + 0x3B)) == 0xA5) || (((s32) *((u8 *) (((u8 *) (&((u8 *) D_88234860)[var_s1])) + 0x3B))) >= 0xA6))
            {
              var_s0++;
              goto loop_7;
            }
          }
          else
            if ((*((u8 *) (((u8 *) (&((u8 *) D_88234860)[var_s1])) + 0x3B))) == 0xA5)
          {
            var_s0++;
            goto loop_7;
          }
          var_s1 = (var_s1 + 1) & 0xFF;
          var_s0++;
        }
        while (var_s1 < ((s32) (*((u8 *) (((u8 *) D_88234860) + 0x3A)))));
      }
      if (((((f32) Display_GetRefreshRate()) * 8.0f) / 60.0f) > 0.0f)
      {
        sp64 = 0.5f;
      }
      else
      {
        sp64 = -0.5f;
      }
      sp68 = Display_GetRefreshRate();
      if (((((f32) Display_GetRefreshRate()) * 5.0f) / 60.0f) > 0.0f)
      {
        sp6C = 0.5f;
      }
      else
      {
        sp6C = -0.5f;
      }
      sp70 = Display_GetRefreshRate();
      sp74 = Display_GetRefreshRate();
      if (((((f32) Display_GetRefreshRate()) * 30.0f) / 60.0f) > 0.0f)
      {
        h[0][0] = 0.5f;
      }
      else
      {
        h[0][0] = -0.5f;
      }
      temp_s3 = Display_GetRefreshRate();
      if (((((f32) Display_GetRefreshRate()) * 5.0f) / 60.0f) > 0.0f)
      {
        h[1][0] = 0.5f;
      }
      else
      {
        h[1][0] = -0.5f;
      }
      temp_s2 = Display_GetRefreshRate();
      if (((((f32) Display_GetRefreshRate()) * 8.0f) / 60.0f) > 0.0f)
      {
        h[2][0] = 0.5f;
      }
      else
      {
        h[2][0] = -0.5f;
      }
      temp_s1 = Display_GetRefreshRate();
      if (((((f32) Display_GetRefreshRate()) * 30.0f) / 60.0f) > 0.0f)
      {
        var_fv1 = 0.5f;
      }
      else
      {
        var_fv1 = -0.5f;
      }
      temp_s0 = Display_GetRefreshRate();
      var_fv0 = (((((f32) Display_GetRefreshRate()) * 8.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);
      // FAKE: the (0, 30.0f) and (0, 8.0f) comma expressions are load-bearing.
      // Hoisting the two ratios into plain f32 locals makes both operands of the
      // following add.s plain loads, so the sign-first operand order of the two
      // last arguments survives; plain 30.0f/8.0f literals score 80 rows.
      rat6 = (((0, 30.0f)) * ((f32) temp_s1)) / 60.0f;
      rat8 = (((0, 8.0f)) * ((f32) temp_s0)) / 60.0f;
      func_88000288(D_88234860 + 0x136, (s16) ((((s32) (h[0][0] + ((30.0f * ((f32) sp74)) / 60.0f))) + ((s32) (((5.0f * ((f32) sp70)) / 60.0f) + sp6C))) + ((s32) (((8.0f * ((f32) sp68)) / 60.0f) + sp64))), 0xFF, 0, (u8) ((s32) (h[1][0] + ((5.0f * ((f32) temp_s3)) / 60.0f))), (u8) ((s32) (h[2][0] + ((8.0f * ((f32) temp_s2)) / 60.0f))), (u8) ((s32) (var_fv1 + rat6)), (u8) ((s32) (var_fv0 + rat8)));
      temp_s0_2 = Display_GetRefreshRate();
      if ((540.0f / ((f32) Display_GetRefreshRate())) > 0.0f)
      {
        var_fv0_2 = 0.5f;
      }
      else
      {
        var_fv0_2 = -0.5f;
      }
      func_88001C6C(((u8 *) D_88234860) + 4, (u16) (*((u8 *) (((u8 *) D_88234860) + 0x3A))), 0xAU, 0xBB, 0x17U, 0xC, (s16) ((s32) ((f32) var_fv0_2 + (540.0f / ((f32) temp_s0_2)))), 0x2E, 0x2E, 0xC, 0x46);
}

void func_88225B70(void) {
    D_880068B8 = 0;
}

void func_88225B7C(void) { D_880068B8 = 1; D_8823474C = 2; }

extern void func_888002DC(void);
void func_88225B98(void) { D_880068B4 = 1; func_888002DC(); }

extern void func_88800020();
void func_88802DCC(s32 mode, u8 *pokemon, void (*open)(void), void (*draw)(void), void (*close)(void), void *swap, u8 arg6, u8 arg7);// PORT: as defined in game/src/fragments/lab_ui_support/fragment37_code.c
extern u8 func_882313A4;

void func_88225BC0(u8 *arg0) { // PORT: a pointer (was s32, truncated)
    func_88800020();
    func_88802DCC(0, arg0, func_88225B70, func_88225B98, func_88225B7C, &func_882313A4, 2, 0);
}

void func_88225C20(void) { Input_SetRepeatController(D_80087200); D_880068B8 = 0; }

extern void func_88001900(void);
void func_88225C48(void) {
    u32 i;

    Input_SetRepeatController(D_80087200);
    func_88001900();
    D_880068B4 = 1;
    for (i = 0; i < D_88234870->lists.lists[0].count; i++) {
        Util_Free(D_88234870->names[0][i]);
    }
    for (i = 0; i < D_88234870->lists.lists[1].count; i++) {
        Util_Free(D_88234870->names[1][i]);
    }
    Util_Free(D_88234870->names[0]);
    Util_Free(D_88234870->names[1]);
    Util_Free(D_88234870->selected[0]);
    Util_Free(D_88234870->selected[1]);
    Util_Free(D_88234870->itemAnim[0]);
    Util_Free(D_88234870->itemAnim[1]);
    Util_Free(D_88234870);
    main_pool_pop_state(0x4C53424C);
}

void func_88225D80(s32 direction) {
    Box *box; // PORT: typed box walk (was 0x14 / 0x18 byte strides)
    s32 i;
    u32 j;
    for (i = 0, box = D_88A01C34; i < 3; i++) {
        for (j = 0; j < D_88A01C30[i].count; j++) {
            switch (i) {
            case 0:
                if (direction == 0) {
                    D_88234870->partySelected = box->isParty;
                } else {
                    box->isParty = D_88234870->partySelected;
                }
                break;
            case 1:
            case 2:
                if (direction == 0) {
                    D_88234870->selected[i - 1][j] = box->isParty;
                } else {
                    box->isParty = D_88234870->selected[i - 1][j];
                }
                break;
            }
            box++;
        }
    }
}

s32 func_88225EA0(void) {
    u32 i;

    for (i = 0; i < D_88234870->lists.lists[0].count; i++) {
        if (D_88234870->selected[0][i] != 0) {
            return 1;
        }
    }
    return 0;
}

s32 func_88225EEC(void) {
    u32 i;

    for (i = 0; i < D_88234870->lists.lists[1].count; i++) {
        if (D_88234870->selected[1][i] != 0) {
            return 1;
        }
    }
    return 0;
}

void func_88225F38(void) {
    s32 first = func_88225EA0();
    s32 second = func_88225EEC();

    if (second + D_88234870->partySelected + first != 0) {
        D_88234870->menuMask.enabled = 0;
        D_88234870->menuFlags[3] = 0;
    } else {
        D_88234870->menuMask.enabled = 1;
        D_88234870->menuFlags[3] = 1;
    }
}

s32 func_88225FA8(void) {
    u32 i;
    s32 c;

    for (i = 0; i < 3; i++) {
        if (D_88234870->rowAnim[i][0] != 0) {
            return 1;
        }
    }
    for (c = 0; c < 2; c++) {
        for (i = 0; i < D_88234870->lists.lists[c].count; i++) {
            if (D_88234870->itemAnim[c][i][0] != 0) {
                return 1;
            }
        }
    }
    return 0;
}

void func_88226058(u8 *arg0, u8 arg1) { arg0[1] = arg1 ? 1 : -1; }

void func_88226080(void *arg0) {
    s8 temp_v0;
    s8 temp_v0_2;
    s8 temp_v0_3;

    temp_v0 = (*(s8 *)((u8 *)(arg0) + (1)));
    if (temp_v0 > 0) {
        (*(s8 *)((u8 *)(arg0) + (0))) = (s8) ((*(s8 *)((u8 *)(arg0) + (0))) + 1);
        temp_v0_2 = (*(s8 *)((u8 *)(arg0) + (0)));
        if (temp_v0_2 == 0) {
            (*(s8 *)((u8 *)(arg0) + (1))) = 0;
            return;
        }
        if (temp_v0_2 == 2) {
            (*(s8 *)((u8 *)(arg0) + (1))) = -1;
        }
    } else if (temp_v0 < 0) {
        (*(s8 *)((u8 *)(arg0) + (0))) = (s8) ((*(s8 *)((u8 *)(arg0) + (0))) - 1);
        temp_v0_3 = (*(s8 *)((u8 *)(arg0) + (0)));
        if (temp_v0_3 == 0) {
            (*(s8 *)((u8 *)(arg0) + (1))) = 0;
            return;
        }
        if (temp_v0_3 == -2) {
            (*(s8 *)((u8 *)(arg0) + (1))) = 1;
        }
    }
}

void func_88226100(void) {
    u32 i;
    s32 c;

    for (i = 0; i < 3; i++) {
        func_88226080(D_88234870->rowAnim[i]);
    }
    for (c = 0; c < 2; c++) {
        for (i = 0; i < D_88234870->lists.lists[c].count; i++) {
            func_88226080(D_88234870->itemAnim[c][i]);
        }
    }
}

// GfxRect_DrawTexturedTile truncates dsdx/dtdy to s16 internally, but this call site passes
// the full 32-bit rounded ratios: the target stores the mfc1 results straight
// into the 0x18/0x1C stack arguments with no sll/sra pair.
//@src/44E70.c

#define ROUND_MAX(x) ((x) + ((x) > 0.0f ? 0.5f : -0.5f))


void func_882261CC(s16 arg0, s16 arg1, u16 arg2, u16 arg3, u8 arg4, s8 arg5) {
    f32 ratio_x;
    f32 ratio_y;
    s32 growth;
    u16 base_x;
    u16 base_y;

    growth = arg5 * 2;
    base_x = arg2;
    base_y = arg3;
    arg2 = (arg2 + growth) & 0xFFFF;
    arg3 = (arg3 + growth) & 0xFFFF;
    // Base-to-grown extent ratio in Q10, passed as the texture-coordinate gradients.
    ratio_x = (f32) base_x * 1024.0f / (f32) arg2;
    ratio_y = (f32) base_y * 1024.0f / (f32) arg3;
    GfxRect_DrawTexturedTile((s16) (arg0 - arg5), (s16) (arg1 - arg5), (s16) arg2, (s16) arg3,
        0, 0, (s32) ROUND_MAX(ratio_x), (s32) ROUND_MAX(ratio_y), 0, arg4);
}

extern void func_8821C2C8(s32);
#define S D_88234870
#define F(o, t) (*(t *)(S + (o)))

void func_88226378(void) {
    s32 buttons;
    u32 i;
    s32 j;
    u8 val;
    s32 mode;
    u8 *p;

    buttons = *(u16 *)((u8 *)D_80087200 + 8);
    if (buttons & 0x4000) {
        if (func_88225FA8() == 0) {
            Audio_PlayCue(0x48);
            for (i = 0; i < D_88234870->windowCount; i++) {
                func_88004990(D_88234870->windows[i]->id, 0);
            }
            D_880068B8 = 1;
        }
    } else if (D_88234870->menuActive != 0) {
        if (buttons & 0x8000) {
            if (func_88225FA8() == 0) {
                mode = D_88234870->menuRow;
                switch (mode) {
                case 0:
                    Audio_PlayCue(0x134);
                    D_88234870->partySelected ^= 1;
                    func_88226058((u8 *)D_88234870->rowAnim[0], D_88234870->partySelected);
                    break;
                case 1:
                    Audio_PlayCue(0x134);
                    if (func_88225EA0() != 0) { val = 0; } else { val = 1; }
                    func_88226058((u8 *)D_88234870->rowAnim[1], val);
                    for (i = 0; i < D_88234870->lists.lists[0].count; i++) {
                        D_88234870->selected[0][i] = val;
                        func_88226058((u8 *)D_88234870->itemAnim[0][i], val);
                    }
                    break;
                case 2:
                    Audio_PlayCue(0x134);
                    if (func_88225EEC() != 0) { val = 0; } else { val = 1; }
                    func_88226058((u8 *)D_88234870->rowAnim[2], val);
                    for (i = 0; i < D_88234870->lists.lists[1].count; i++) {
                        D_88234870->selected[1][i] = val;
                        func_88226058((u8 *)D_88234870->itemAnim[1][i], val);
                    }
                    break;
                case 3:
                    Audio_PlayCue(0x5C);
                    func_88225D80(1);
                    func_8821C2C8(0);
                    func_8821C0B0();
                    func_8800225C(D_88006880, 0, 0);
                    for (i = 0; i < D_88234870->windowCount; i++) {
                        func_88004990(D_88234870->windows[i]->id, 0);
                    }
                    D_880068B8 = 1;
                    break;
                }
            }
        } else if ((D_88234870->menuRow == 1 || D_88234870->menuRow == 2) && (buttons & 0x100)) {
            Audio_PlayCue(0x46);
            D_88234870->menuActive = 0;
        } else {
            func_88002720(&D_88234870->menuRow, 4, &D_88234870->menuMask);
        }
    } else if (buttons & 0x8000) {
        if (func_88225FA8() == 0) {
            Audio_PlayCue(0x134);
            switch (D_88234870->menuRow) {
            case 1: {
                s16 idx = D_88234870->lists.lists[0].selection;
                D_88234870->selected[0][idx] ^= 1;
                func_88226058((u8 *)D_88234870->itemAnim[0][idx], D_88234870->selected[0][idx]);
                break;
            }
            case 2: {
                s16 idx = D_88234870->lists.lists[1].selection;
                D_88234870->selected[1][idx] ^= 1;
                func_88226058((u8 *)D_88234870->itemAnim[1][idx], D_88234870->selected[1][idx]);
                break;
            }
            }
        }
    } else if (buttons & 0x200) {
        Audio_PlayCue(0x46);
        D_88234870->menuActive = 1;
    } else {
        mode = D_88234870->menuRow;
        if (mode == 1 || mode == 2) {
            LabListColumn *column = &D_88234870->lists.lists[D_88234870->menuRow - 1];
            func_88002720(&column->selection, column->count, &column->mask);
        }
    }
    mode = D_88234870->menuRow;
    switch (mode) {
    case 1:
    case 2:
        D_88234870->windows[1]->window.red = 0xDC;
        D_88234870->windows[1]->window.green = 0xDC;
        D_88234870->windows[1]->window.blue = 0xB4;
        break;
    default:
        D_88234870->windows[1]->window.red = 0x96;
        D_88234870->windows[1]->window.green = 0x96;
        D_88234870->windows[1]->window.blue = 0x82;
        break;
    }
    if (D_88234870->windowCount == 3) {
        if (D_88234870->menuRow == 2) {
            D_88234870->windows[2]->window.red = 0xFF;
            D_88234870->windows[2]->window.green = 0xAA;
            D_88234870->windows[2]->window.blue = 0x8C;
        } else {
            D_88234870->windows[2]->window.red = 0x96;
            D_88234870->windows[2]->window.green = 0x96;
            D_88234870->windows[2]->window.blue = 0x82;
        }
    }
    func_88225F38();
    func_88226100();
}
#undef F
#undef S

extern s32 Font_MeasureString(s32,s32,void *);
extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, void *mask); // PORT: as defined (mask is an F29TextMask) in src/fragments/pokemon_lab_support/fragment29_168330.c

extern u8 *D_882345CC; // PORT: a pointer (fragment31_port_globals.c)
extern void func_88002BA0();
extern void Texture_LoadMultiBlock();
extern void Texture_LoadBlock();
extern void TextureFont_SetSpacing();
extern void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char *format, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
// PORT: Text_GetString is declared in port_types.h
extern void func_88000FC4();
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c
#define ST ((u8 *)D_88234870)
#define F(o, t) (*(t *)(ST + (o)))

void func_88226918(s32 arg0) {
    LabWindow *M; // PORT: typed (were byte offsets into the transfer-select block)
    u32 i;
    s32 s0;
    s32 x;
    LabListColumn *A;
    u8 *B;
    s32 y;
    s8 (*C)[2];
    Box *s2;

    switch (arg0 = D_88234870->menuRow) {
    case 1:
        A = &D_88234870->lists.lists[0];
        B = D_88234870->selected[0];
        C = D_88234870->itemAnim[0];
        s2 = &D_88A01C34[D_88A01C30[0].count];
        break;
    case 2:
        A = &D_88234870->lists.lists[1];
        B = D_88234870->selected[1];
        C = D_88234870->itemAnim[1];
        s2 = &D_88A01C34[D_88A01C30[0].count + D_88A01C30[1].count];
        break;
    }

    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(US_JP(0xB2, 0xA4), 0xB3, 0xB1);
    gSPDisplayList(D_800D0510++, D_80094E38);
    func_88002BA0(0xFF, 0xFF, 0xFF);
    TextureFont_Begin(0xEF, 0);
    Texture_LoadMultiBlock(D_8800ECC8, 0x100, 2);
    func_88002EC0(US_JP(0xE7, 0xD9), 0x10B, 0x44, 0x1E, 2);
    TextureFont_SetSpacing(2);
    TextureFont_Printf(Font_MeasureString(8, 1, Text_GetString(0x25, 0x2C)) + 0xD6, 0xC3, 0, "%d/%d",
                  D_88A01C34[0].count, D_88A01C34[0].capacity);
    TextureFont_SetSpacing(1);
    i = 0;
    switch (arg0 = D_88234870->menuRow) {
    case 1:
    case 2:
        M = &D_88234870->windows[1]->window;
        s0 = D_88234870->lists.width + M->targetX + 0x34;
        x = M->targetY + 0xC;
        for (i = 0; i < A->count; i++) {
            func_88000FC4(s0, x, 1, 2, s2->count, s2->capacity);
            x += 0x14;
            s2++;
        }
        i = 0;
        break;
    }
    switch (arg0 = D_88234870->menuRow) {
    case 1:
    case 2:
        gDPPipeSync(D_800D0510++);
        gDPSetEnvColor(D_800D0510++, 255, 255, 0, 255);
        Texture_LoadBlock(D_882345CC);
        GfxRect_DrawTextured(0x15C, (s16)(D_88234870->menuRow * 0x1A + 0xBF), 0xA, *(s16 *)(D_882345CC + 2), 0, 0,
                             0x400, 0x400, 0);
        if (D_88234870->menuRow == 1) {
            x = D_88234870->lists.lists[0].selection;
        } else {
            x = D_88234870->lists.lists[1].selection;
        }
        if (Game_GetLanguageMode() == 0) {
            x++;
        }
        GfxRect_DrawTextured(US_JP(0x17D, 0x16F), (s16)(x * 0x14 + 0x89), 0xA, *(s16 *)(D_882345CC + 2), 0x120, 0,
                             -0x400, 0x400, 0);
        break;
    }
    gDPPipeSync(D_800D0510++);
    gDPSetRenderMode(D_800D0510++, 0x504240, 0);
    gDPSetCombine(D_800D0510++, 0xFFFFFF, 0xFFFCF279);
    Texture_LoadBlock(D_88234870->images[0]);
    Texture_LoadMultiBlock(D_88234870->images[1], 0x80, 1);
    Texture_LoadMultiBlock(D_88234870->images[2], 0x100, 2);
    Texture_LoadMultiBlock(D_88234870->images[3], 0x180, 3);
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            y = (D_88234870->partySelected != 0) ? 0 : 1;
            break;
        case 1:
            y = (func_88225EA0() != 0) ? 0 : 1;
            break;
        case 2:
            y = (func_88225EEC() != 0) ? 0 : 1;
            break;
        }
        func_882261CC(0xB6, i * 0x1A + 0xBD, (u16)D_88234870->images[0][0], (u16)D_88234870->images[0][1], y,
                      D_88234870->rowAnim[i][0] * 3);
    }
    switch (arg0 = D_88234870->menuRow) {
    case 1:
    case 2:
        for (i = 0; i < A->count; i++) {
            x = (*B != 0) ? 2 : 3;
            M = &D_88234870->windows[1]->window;
            func_882261CC(M->targetX + 0x18, (s16)(M->targetY + i * 0x14 + 0xB),
                          (u16)D_88234870->images[2][0], (u16)D_88234870->images[2][1], x, C[i][0] * 2);
            B++;
        }
        i = 0;
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(4, 1);
    Font_DrawString(D_8800687C, 0xB2, 0x9D, Text_GetString(0x25, 0x2A), 1);
    switch (arg0 = D_88234870->menuRow) {
    case 1:
    case 2:
        M = &D_88234870->windows[1]->window;
        func_88002820((s16)(M->targetX + 0x2E), (s16)(M->targetY + 0xB), 0, A->strings,
                      A->count, D_88234870->lists.spacingY, &A->mask);
        break;
    }
    Font_SetActive(8, 1);
    x = 0xBD;
    for (i = 0; i != 3; i++) {
        Font_DrawString(D_8800687C, US_JP(0xD0, 0xC2), x, Text_GetString(0x25, i + 0x2C), 1);
        x += 0x1A;
    }
    if (D_88234870->menuFlags[3] != 0) {
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0x64);
    }
    Font_PrintfAligned(0x108, 0x110, 1, Text_GetString(0x25, 0x2F));
    if (D_88234870->windowCount == 3 && D_88234870->menuRow == 2) {
        LabPCTextList *p = &D_88234870->heading;
        Font_SetLineHeight(0x1A);
        Font_SetEnvColor(0xFF, 0xFF, 0xFF, 0xFF);
        Font_DrawAlignedText(p->x, p->y, p->align, (const char *)p->strings[0]);
    }
    Font_EndDraw();
    if (D_88234870->menuActive != 0) {
        if (D_88234870->menuRow == 3) {
            Ui_DrawGoldCorners(0xE2, 0x106, 0x4E, 0x28);
        } else {
            Ui_DrawGoldCorners(0xB1, D_88234870->menuRow * 0x1A + 0xB8, 0x9C, 0x1E);
        }
    } else {
        if (D_88234870->menuRow == 1) {
            y = D_88234870->lists.lists[0].selection;
        } else {
            y = D_88234870->lists.lists[1].selection;
        }
        M = &D_88234870->windows[1]->window;
        Ui_DrawGoldCorners(M->targetX + 0x13, M->targetY + y * 0x14 + 6, D_88234870->lists.totalWidth + 0xA, 0x1A);
    }
}

#undef F
#undef ST

// Unreferenced empty strings that follow func_88226918's "%d/%d" in .rodata.
const char D_882343C8[] = "";
const char D_882343CC[] = "";

// PORT: Text_GetString is declared in port_types.h

extern void *Text_GetString(s32 arg0, s32 arg1); // PORT: as defined in src/4CC20.c
extern void ResourceManager_LoadTextureFile(s32);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern u16 Save_GetRecordListCount(s32);
extern void Save_GetBoxName(s32, void *);
extern u16 GbSave_GetRecordListCount(s32, s32);
extern void GbSave_GetBoxName(s32, u32, void *);
// PORT: func_88002AA8 is declared in fragment30_globals.h
extern u8 func_880032C4(void *);
// PORT: main_pool_push_state is declared in main_pool.h

#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))


void func_88227224(void) {
    LabPcTransferSelect *st; // PORT: host-typed block (was Util_Malloc(0xC0) read at N64 offsets)
    s32 var_v0;
    s32 var_s1_2;
    u32 var_s1;
    s32 c;

    main_pool_push_state(0x4C53424C);
    st = D_88234870 = Util_Malloc(sizeof(LabPcTransferSelect));
    ResourceManager_LoadTextureFile(0x12);
    st->images[0] = (s16 *)ResourceManager_GetTexture(0x12, 1);
    st->images[1] = (s16 *)ResourceManager_GetTexture(0x12, 0);
    st->images[2] = (s16 *)ResourceManager_GetTexture(0x12, 3);
    st->images[3] = (s16 *)ResourceManager_GetTexture(0x12, 2);
    if (func_8800005C() != 0) {
        st->windowCount = 3;
    } else {
        st->windowCount = 2;
    }
    st->lists.unk_00 = 1;
    st->lists.lists[0].count = GbSave_GetRecordListCount(D_88006868, 0x21);
    st->lists.lists[1].count = Save_GetRecordListCount(0x11);
    st->names[0] = Util_Malloc(st->lists.lists[0].count * sizeof(u8 *));
    st->names[1] = Util_Malloc(st->lists.lists[1].count * sizeof(u8 *));
    for (var_s1 = 0; var_s1 < st->lists.lists[0].count; var_s1++) {
        st->names[0][var_s1] = Util_Malloc(9U);
        GbSave_GetBoxName(D_88006868, var_s1, st->names[0][var_s1]);
    }
    for (var_s1 = 0; var_s1 < st->lists.lists[1].count; var_s1++) {
        st->names[1][var_s1] = Util_Malloc(0x12U);
        Save_GetBoxName(var_s1, st->names[1][var_s1]);
    }
    st->lists.lists[0].strings = st->names[0];
    st->lists.lists[1].strings = st->names[1];
    st->lists.font = 4;
    st->lists.spacingX = 1;
    st->lists.spacingY = 4;
    st->lists.lists[0].selection = 0;
    st->lists.lists[1].selection = 0;
    st->lists.lists[0].mask = D_88006020[0];
    st->lists.lists[1].mask = D_88006020[0];
    if (func_880032C4(&D_88006020) == 0) {
        var_s1_2 = 0;
    } else {
        var_s1_2 = 2;
    }
    st->windows[0] = &D_8800ED50[func_88004804(NULL, 3, 0xA7, 0x92, 0, 1, 0xDC, 0xDC, 0xB4, func_88226378,
                                               (LabWindowCallback)func_88226918, func_88225C20, func_88225C48, var_s1_2, 0)];
    st->windows[0]->window.targetWidth = 0xCA;
    st->windows[0]->window.targetHeight = 0xA7;
    if (Game_GetLanguageMode() == 0) {
        var_v0 = 0x92;
    } else {
        var_v0 = 0x7E;
    }
    st->windows[1] = &D_8800ED50[func_88004804(&st->lists, 1, 0x175, var_v0, 0, 1, 0x96, 0x96, 0x82, D_88000E4C,
                                               D_88000E4C, D_88000E4C, D_88000E4C, var_s1_2, 0)];
    if (st->windowCount == 3) {
        st->headingStrings[0] = Text_GetString(0x25, 0x36);
        func_88002AA8(&st->heading, 0, st->headingStrings, 1, 8, 1, 6, 0xF, 0x12, 0xD, 0x10, 0, 0, &D_88006020);
        st->windows[2] = &D_8800ED50[func_88004804(&st->heading, 0, 0x170, 0x13D, 2, 1, 0x96, 0x96, 0x82, D_88000E4C,
                                                   D_88000E4C, D_88000E4C, D_88000E4C, var_s1_2, 0)];
    }
    D_880068B4 = 0;
    st->selected[0] = Util_Malloc(st->lists.lists[0].count);
    st->selected[1] = Util_Malloc(st->lists.lists[1].count);
    func_88225D80(0);
    st->menuActive = 1;
    st->menuRow = 3;
    _bzero(st->menuFlags, 4);
    st->menuMask.flags = st->menuFlags;
    func_88225F38();
    _bzero(st->rowAnim, 6);
    for (c = 0; c < 2; c++) {
        st->itemAnim[c] = Util_Malloc(st->lists.lists[c].count * 2);
        _bzero(st->itemAnim[c], st->lists.lists[c].count * 2);
    }
}

void func_882277D0(void) { Input_SetRepeatController(D_80087200); D_880068B8 = 0; }

// PORT: host layout of the block behind D_88234880 (the move dialog, 0x68 bytes on the N64). Offsets in comments are the
// N64's; its window pointers, label pointers and the two-column list (a LabListPair, 0x08..0x37) are 8-byte host pointers.
typedef struct LabPCMoveDialog {
    /* 0x00 */ u8 *window;
    /* 0x04 */ u8 *window2;
    /* 0x08 */ LabListPair pair;    // list1 is lists[0] (0x0C), list2 is lists[1] (0x1C)
    /* 0x38 */ u8 **names1;
    /* 0x3C */ u8 **names2;
    /* 0x40 */ s32 active;
    /* 0x44 */ s16 mode;
    /* 0x48 */ F31TextMask mask;
    /* 0x50 */ u8 flags[3];
    /* 0x54 */ u8 *labels[3];
    /* 0x60 */ s16 labelWidth;
    /* 0x64 */ s32 saved;
} LabPCMoveDialog;
#define MOVE_DLG ((LabPCMoveDialog *)D_88234880)

// PORT: Util_Free is declared in port_types.h
void func_882277F8(void) {
    u32 i;

    for (i = 0; i < MOVE_DLG->pair.lists[0].count; i++) {
        Util_Free(MOVE_DLG->names1[i]);
    }
    for (i = 0; i < MOVE_DLG->pair.lists[1].count; i++) {
        Util_Free(MOVE_DLG->names2[i]);
    }
    Util_Free(MOVE_DLG->pair.lists[0].mask.flags);
    Util_Free(MOVE_DLG->pair.lists[1].mask.flags);
    Util_Free(MOVE_DLG->names1);
    Util_Free(MOVE_DLG->names2);
    Util_Free(D_88234880);
}

extern void func_88001900(void);

void func_882278EC(void) {
    func_88001900();
    D_880068B4 = MOVE_DLG->saved;
    func_882277F8();
}

extern void func_88004990(u8, s32);
void func_88227924(void) {
    func_88004990(MOVE_DLG->window[0], 0);
    func_88004990(MOVE_DLG->window2[0], 0);
    D_880068B8 = 1;
}

// PORT: Text_GetString is declared in port_types.h
extern void func_88903B00();
void func_88227974(void *arg0) {
    void *temp;

    temp = Text_GetString(0x1F, arg0);
    LabPC_OpenMessageDialog(temp, 0x17C, 0x11F, 4, 0xFF, 0xAA, 0x8C, 2, 1, (s32 *)(MOVE_DLG->window + 0x2C), NULL, (s32 *)func_88903B00, D_88000E4C);
}

extern void func_882017F8(u8 *arg0, u8 *arg1, s8 arg2);// PORT: as defined in game/src/fragments/lab_pc/fragment31_174460.c
extern void func_882017F8(u8 *arg0, u8 *arg1, s8 arg2); // PORT: as defined in src/fragments/lab_pc/fragment31_174460.c

void func_88227A04(void *arg0) {
    Audio_PlayCue(0x5D);
    Audio_PlayCue(0x63);
    D_88234746 = 0;
    func_882310A0();
    func_882017F8(D_882345F4, arg0, (*(s8 *)((u8 *)(arg0) + (0x15))));
    MOVE_DLG->saved = 0;
    func_88227924();
}

extern s32 func_8800005C(void);
extern u8 func_88203FB4(void);




void func_88227A60(void) {
    LabListColumn *list = NULL;
    u8 *target = NULL;
    s32 result;
    u8 unk;
    u16 pressed;

    if (D_889041B8 != 0) {
        return;
    }
    switch (MOVE_DLG->mode) {
    case 1:
        list = &MOVE_DLG->pair.lists[0];
        target = (u8 *)(D_88A01C34 + list->selection + D_88A01C30[0].count); // PORT: Box stride (was 0x18)
        break;
    case 2:
        list = &MOVE_DLG->pair.lists[1];
        target = (u8 *)(D_88A01C34 + D_88A01C30[0].count + list->selection + D_88A01C30[1].count);
        break;
    }
    if (MOVE_DLG->active != 0) {
        pressed = *(u16 *)((u8 *)D_80087200 + 8);
        if (pressed & 0x4000) {
            Audio_PlayCue(0x48);
            func_88227924();
        } else if (pressed & 0x8000) {
            result = func_88201F7C((void *)(D_882345F4 + 8));
            unk = ((BoxEntry58 *)D_882345F4)->box->group->index; // PORT: was the N64 box->group->index word reads
            if (MOVE_DLG->mode == 0) {
                if (func_8800005C() != 0 && Item_IsMail(*(u8 *)(D_882345F4 + 9)) != 0) {
                    Audio_PlayCue(0x47);
                    func_88227974((void *)0x10);
                } else if (result == 0 && unk == 2) {
                    Audio_PlayCue(0x47);
                    func_88227974((void *)0x12);
                } else {
                    func_88227A04(D_88A01C34);
                }
            } else {
                Audio_PlayCue(0x47);
                if (func_8800005C() == 0 && Item_IsMail(*(u8 *)(D_882345F4 + 9)) != 0 &&
                    MOVE_DLG->mode == 1) {
                    func_88227974((void *)0xF);
                } else if (func_8800005C() != 0 && Item_IsMail(*(u8 *)(D_882345F4 + 9)) != 0 &&
                    MOVE_DLG->mode != 2) {
                    func_88227974((void *)0x10);
                } else if (result == 0 &&
                    ((MOVE_DLG->mode == 2 && unk != 2) ||
                     (MOVE_DLG->mode != 2 && unk == 2))) {
                    func_88227974((void *)0x12);
                } else if (func_8800005C() == 0 && Item_IsMail(*(u8 *)(D_882345F4 + 9)) != 0 &&
                    MOVE_DLG->mode == 2 && unk != 2 && func_88203FB4() == 0) {
                    func_88227974((void *)0x11);
                } else {
                    MOVE_DLG->active = 0;
                }
            }
        } else {
            func_88002720(&MOVE_DLG->mode, 3, &MOVE_DLG->mask);
        }
    } else {
        pressed = *(u16 *)((u8 *)D_80087200 + 8);
        if (pressed & 0x4000) {
            Audio_PlayCue(0x48);
            MOVE_DLG->active = 1;
        } else if (pressed & 0x8000) {
            func_88227A04(target);
        } else {
            switch (MOVE_DLG->mode) {
            case 1:
            case 2:
                func_88002720(&list->selection, list->count, &list->mask);
                break;
            }
        }
    }
    switch (MOVE_DLG->mode) {
    default:
        MOVE_DLG->window2[0x1C] = 0x96;
        MOVE_DLG->window2[0x1D] = 0x96;
        MOVE_DLG->window2[0x1E] = 0x82;
        break;
    case 1:
    case 2:
        MOVE_DLG->window2[0x1C] = 0xDC;
        MOVE_DLG->window2[0x1D] = 0xDC;
        MOVE_DLG->window2[0x1E] = 0xB4;
        break;
    }
}

extern s32 TextureFont_Begin(s32,s32);




extern void func_880008B0(s16,s16,s16);

extern void func_88002BA0(s32,s32,s32);

extern void TextureFont_SetSpacing(s32);

extern s32 Font_MeasureString(s32,s32,void *);

extern void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char *format, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)

extern void func_88000FC4(s32,s32,s32,s32,s32,s32);



// PORT: func_8004C54C is declared in port_types.h


extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3); // PORT: as defined in src/4CC20.c

extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw); // PORT: as defined in src/47580.c

extern void func_88002820(s16 x, s16 y, s8 style, u8 **text, u16 count, s16 spacing, void *mask); // PORT: as defined (mask is an F29TextMask) in src/fragments/pokemon_lab_support/fragment29_168330.c


extern void func_880009A8(s32,s16,s16,s16,s32,s32,s32);



void func_88227EE8(s32 arg0) {
    u8 i;
    s16 x;
    s16 y;
    LabListColumn *list = NULL;
    Box *entry = NULL; // PORT: the group's boxes are host-sized Box records (was a 24-byte stride)
    s32 row;
    switch (arg0 = MOVE_DLG->mode) {
    case 1:
        entry = &D_88A01C34[D_88A01C30[0].count];
        list = &MOVE_DLG->pair.lists[0];
        break;
    case 2:
        entry = &D_88A01C34[D_88A01C30[0].count + D_88A01C30[1].count];
        list = &MOVE_DLG->pair.lists[1];
        break;
    }
    gSPDisplayList(D_800D0510++, D_80094DE0);
    func_880008B0(US_JP(178, 170),199,151);
    gSPDisplayList(D_800D0510++, D_80094E38);
    {
    u8 text[64];
    func_88002BA0(255,255,255);
    TextureFont_Begin(239,0);
    TextureFont_SetSpacing(2);
    TextureFont_Printf(188 + Font_MeasureString(8,1,Text_GetString(37,(void *)44)),215,0,"%d/%d",D_88A01C34[0].count,D_88A01C34[0].capacity);
    if ((arg0 = MOVE_DLG->mode) == 1 || arg0 == 2) {
        x = MOVE_DLG->pair.width + *(s16 *)(MOVE_DLG->window2 + 12) + 30;
        y = *(s16 *)(MOVE_DLG->window2 + 14) + 12;
        for (i = 0; i < list->count; i++) {
            func_88000FC4(x,y,1,2,entry->count,entry->capacity);
            y += 20;
            entry++;
        }
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    Font_SetActive(4,1);
    func_8004C54C(37,MOVE_DLG->labels[((BoxEntry58 *)D_882345F4)->box->group->index]);
    Font_SetLineHeight(20);
    Font_DrawString(D_8800687C,US_JP(178, 170),157,Text_FormatString(text,64,37,43),1);
    }
    if ((arg0 = MOVE_DLG->mode) == 1 || arg0 == 2) {
        func_88002820(*(s16 *)(MOVE_DLG->window2 + 12) + 24,
            *(s16 *)(MOVE_DLG->window2 + 14) + 11,0,
            list->strings,list->count,MOVE_DLG->pair.spacingY,&list->mask);
    }
    Font_SetActive(8,1);
    func_88002820(182,209,0,MOVE_DLG->labels,3,6,&MOVE_DLG->mask);
    Font_EndDraw();
    if (MOVE_DLG->active) {
        func_880009A8(*(s32 *)(MOVE_DLG->window + 0x2C),182,(s16)(209+26 * MOVE_DLG->mode),MOVE_DLG->labelWidth,20,5,5);
    } else {
        Ui_DrawSelectionCorners(177,204+26 * MOVE_DLG->mode,MOVE_DLG->labelWidth+10,30,150,150,90,0);
        row = MOVE_DLG->mode==1 ? (s8)MOVE_DLG->pair.lists[0].selection : (s8)MOVE_DLG->pair.lists[1].selection;
        Ui_DrawGoldCorners(*(s16 *)(MOVE_DLG->window2+12)+19,*(s16 *)(MOVE_DLG->window2+14)+20*row+6,MOVE_DLG->pair.totalWidth+10,26);
    }
}
extern s32 Font_MeasureString();
extern void func_88903B00();


void func_88228390(void) {
    u8 j;
    u8 i;
    s16 posX;
    s32 idx;
    Color_RGBA8 color;
    LabListColumn *list;
    Box *cur;

    D_88234880 = Util_Malloc(sizeof(LabPCMoveDialog));
    _bzero(D_88234880, sizeof(LabPCMoveDialog));
    MOVE_DLG->pair.unk_00 = 0;
    MOVE_DLG->pair.font = 4;
    MOVE_DLG->pair.spacingX = 1;
    MOVE_DLG->pair.spacingY = 4;
    cur = D_88A01C34 + D_88A01C30[0].count; // PORT: Box stride (was * 0x18)
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            list = &MOVE_DLG->pair.lists[0];
            list->count = GbSave_GetRecordListCount(D_88006868, 0x21);
            MOVE_DLG->names1 = Util_Malloc(list->count * sizeof(u8 *));
            for (j = 0; j < list->count; j++) {
                MOVE_DLG->names1[j] = Util_Malloc(9);
                GbSave_GetBoxName(D_88006868, (s32)j, MOVE_DLG->names1[j]);
            }
            list->strings = MOVE_DLG->names1;
        } else {
            list = &MOVE_DLG->pair.lists[1];
            list->count = Save_GetRecordListCount(0x11);
            MOVE_DLG->names2 = Util_Malloc(list->count * sizeof(u8 *));
            for (j = 0; j < list->count; j++) {
                MOVE_DLG->names2[j] = Util_Malloc(0x12);
                Save_GetBoxName(j, MOVE_DLG->names2[j]);
            }
            list->strings = MOVE_DLG->names2;
        }
        list->selection = 0;
        list->mask.enabled = 0;
        list->mask.flags = Util_Malloc(list->count);
        for (j = 0; j < list->count; j++, cur++) {
            if (cur == ((BoxEntry58 *)D_882345F4)->box || cur->capacity == cur->count) {
                list->mask.enabled = 1;
                list->mask.flags[j] = 1;
                if (list->selection == j) {
                    list->selection++;
                }
            } else {
                list->mask.flags[j] = 0;
            }
        }
    }
    MOVE_DLG->active = 1;
    MOVE_DLG->mode = 0;
    MOVE_DLG->mask.enabled = 0;
    MOVE_DLG->mask.flags = MOVE_DLG->flags;
    if (D_88A01C34 == ((BoxEntry58 *)D_882345F4)->box || D_88A01C34[0].count == D_88A01C34[0].capacity) {
        MOVE_DLG->mask.enabled = 1;
        MOVE_DLG->flags[0] = 1;
        MOVE_DLG->mode = 1;
    }
    if (MOVE_DLG->pair.lists[0].count == MOVE_DLG->pair.lists[0].selection) {
        MOVE_DLG->mask.enabled = 1;
        MOVE_DLG->flags[1] = 1;
        if (MOVE_DLG->mode == 1) {
            MOVE_DLG->mode = 2;
        }
    }
    if (MOVE_DLG->pair.lists[1].count == MOVE_DLG->pair.lists[1].selection) {
        MOVE_DLG->mask.enabled = 1;
        MOVE_DLG->flags[2] = 1;
        if (MOVE_DLG->mode == 2) {
            MOVE_DLG->mode = 3;
        }
    }
    if (MOVE_DLG->mode == 3) {
        func_882277F8();
        LabPC_OpenMessageDialog(Text_GetString(0x25, (void *)0x37), US_JP(0x17C, 0x178), 0x11F, 4, 0xFF, 0xAA, 0x8C, 2, 0, &D_880068B4,
                                &D_880068B8, func_88903B00, D_88000E4C);
        return;
    }
    idx = func_88004804(0, 3, US_JP(0xA7, 0x9F), 0x92, 0, 1, 0xDC, 0xDC, 0xB4, func_88227A60, func_88227EE8, func_882277D0,
                        func_882278EC, 2, 0);
    MOVE_DLG->window = (u8 *)&D_8800ED50[idx];
    *(s16 *)(MOVE_DLG->window + 0x10) = 0xB0;
    *(s16 *)(MOVE_DLG->window + 0x12) = 0x97;
    if (Game_GetLanguageMode() == 0) {
        posX = 0x92;
    } else {
        posX = 0x7E;
    }
    if (MOVE_DLG->flags[0] == 1) {
        Color_SetRGB(&color, 0xDC, 0xDC, 0xB4);
    } else {
        Color_SetRGB(&color, 0x96, 0x96, 0x82);
    }
    MOVE_DLG->window2 = (u8 *)&D_8800ED50[func_88004804(&MOVE_DLG->pair, 1, 0x15B, posX, 0, 1, color.r, color.g, color.b, (s32 *)D_88000E4C,
                        (s32 *)D_88000E4C, (s32 *)D_88000E4C, (s32 *)D_88000E4C, 2, 0)];
    D_880068B4 = 0;
    MOVE_DLG->saved = 1;
    for (j = 0; j < 3; j++) {
        MOVE_DLG->labels[j] = Text_GetString(0x25, (void *)(j + 0x2C));
    }
    MOVE_DLG->labelWidth = Font_MeasureString(8, 1, MOVE_DLG->labels[0]) + 0x22;
    for (j = 0; j < 2; j++) {
        if (Font_MeasureString(8, 1, MOVE_DLG->labels[j + 1]) < (u16)MOVE_DLG->labelWidth) {
            MOVE_DLG->labelWidth = (u16)MOVE_DLG->labelWidth;
        } else {
            MOVE_DLG->labelWidth = Font_MeasureString(8, 1, MOVE_DLG->labels[j + 1]);
        }
    }
}

