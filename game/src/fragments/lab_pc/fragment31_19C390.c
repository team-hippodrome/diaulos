#include "global.h"
#include "controller.h"
#include "fragment31.h"
#include "47580.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"
#include "fragments/pokemon_lab_support/fragment29.h"
#include "3E40.h"
#include "fragment30_globals.h"


extern void Input_SetRepeatController(void *); // PORT: a pointer

void func_88229110(void) {
    Input_SetRepeatController(D_80087200);
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h

void func_88229138(void) {
    unk_D_882348B0 *state = D_882348B0;

    if (state->unk_1AC != 0) {
        state->onConfirm();
    } else {
        Input_SetRepeatController(D_80087200);
        func_88001900();
        D_880068B4 = 1;
    }
    Util_Free(D_882348B0);
}

/* mkdraft:func_882291A4 begin */
extern s32 GbTower_PollPortState(s32);
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3);// PORT: as defined in game/src/4CC20.c
// PORT: Text_GetString is declared in port_types.h


extern s32 func_8005A228(s8);
extern void *Text_FormatString(void *arg0, s32 arg1, s32 arg2, s32 arg3); // PORT: as defined in src/4CC20.c
extern void *Text_GetString(s32 arg0, s32 arg1); // PORT: as defined in src/4CC20.c
extern s16 Envelope_Advance(void *);


// Every field access re-reads the global D_882348B0 rather than caching the
// pointer in a local: the calls in this function may replace the object.


void func_882291A4(void) {
    s32 pressed;
    LabPCTextList *p;

    if (D_882348B0->unk_1AE != 0) {
        if (D_882348B0->unk_1AE == (D_882348B0->unk_1AD + 2)) {
            if (D_882348B0->unk_1AF == 1) {
                switch (GbTower_PollPortState(D_88006868)) {
                case 1:
                    D_882348B0->unk_1B1 = 1;
                    break;
                case 3:
                    D_882348B0->unk_1B1 = 3;
                    break;
                case 2:
                    D_882348B0->unk_1AF = 2;
                    D_882348B0->unk_1B0 = 3;
                    D_882348B0->unk_1B1 = 0;
                    break;
                }
            }
            if (D_882348B0->unk_1AF == 2) {
                D_882348B0->unk_1B0 = D_882348B0->unk_1B0 - 1;
                if (D_882348B0->unk_1B0 == 1) {
                    Audio_PlayCue(0x12C);
                } else if (D_882348B0->unk_1B0 <= 0) {
                    D_882348B0->unk_1AF = 0;
                    D_882348B0->unk_1B0 = 0;
                }
            }
            if (D_882348B0->unk_1AF == 0) {
                if (func_88201048() != 0) {
                    Audio_PlayCue(0x12D);
                    func_88004990(D_882348B0->window->id, 0);
                    D_880068B8 = 1;
                    D_882348B0->unk_1AC = 1;
                    D_882348B0->unk_1B1 = -1;
                } else {
                    D_882348B0->unk_1AF = 1;
                    Audio_PlayCue(0x61);
                    D_882348B0->unk_1B1 = 2;
                    switch (GbTower_PollPortState(D_88006868)) {
                    case 1:
                        D_882348B0->unk_1B1 = 1;
                        break;
                    case 3:
                        D_882348B0->unk_1B1 = 3;
                        break;
                    }
                }
            }
        } else {
            D_882348B0->unk_1AE = D_882348B0->unk_1AE + 1;
        }
    } else {
        p = &D_882348B0->body.text;
        sprintf(D_882348B0->format, "<COL1,LOAD,240,120,30,%d>", Envelope_Advance(&D_882348B0->blink));
        D_882348B0->body.heading[0] = Text_FormatString(D_882348B0->headingBuffer, 0x100, 0x27, 1);
        pressed = D_80087200->buttonsPressed;
        if (pressed & 0x4000) {
            Audio_PlayCue(0x48);
            func_88004990(D_882348B0->window->id, 0);
            D_880068B8 = 1;
            D_882348B0->unk_1AC = 0;
        } else if (pressed & 0x8000) {
            if (p->selected == 0) {
                Audio_PlayCue(0x12C);
                D_882348B0->body.font = 0x10;
                D_882348B0->body.x =
                    (D_882348B0->window->window.targetWidth >> 1) +
                    D_882348B0->window->window.targetX;
                D_882348B0->body.y =
                    D_882348B0->body.y +
                    ((D_882348B0->body.ruleY - D_882348B0->body.y - 6) >> 1) -
                    (Font_GetHeight(D_882348B0->body.font) >> 1);
                D_882348B0->body.align = 1;
                D_882348B0->body.heading[0] = Text_GetString(0x27, 3);
                p->active = 2;
                D_882348B0->unk_1AE = 1;
            } else {
                func_88004990(D_882348B0->window->id, 0);
                D_880068B8 = 1;
                D_882348B0->unk_1AC = 2 - p->selected;
                if (p->selected == 1) {
                    Audio_PlayCue(0x12E);
                } else {
                    Audio_PlayCue(0x48);
                }
            }
        } else {
            func_88002720(&p->selected, p->count, &p->mask);
        }
    }
    D_8800EF40 = D_882348B0->unk_1B1;
    if (D_882348B0->unk_1B1 != -1) {
        D_8800EF41 = D_88006868;
    }
}
/* mkdraft:func_882291A4 end */

extern void func_8821D930(u8 *arg0);// PORT: as defined in game/src/fragments/lab_pc/fragment31_190BB0.c
void func_882295BC(void) {
    func_8821D930((u8 *)&D_882348B0->body);
}

// PORT: Util_Malloc is declared in port_types.h
// PORT: func_8004C54C is declared in port_types.h
// PORT: Text_GetString is declared in port_types.h


extern s32 func_8004C54C(s32 index, const void *value); // PORT: as defined in src/4CC20.c
extern void *Text_GetString(s32 arg0, s32 arg1); // PORT: as defined in src/4CC20.c
extern void func_88000288(void *, s32, s32, s32, s32, s32, s32, s32);
// PORT: func_88002AA8 is declared in fragment30_globals.h



// Spawns the "<COL1,LOAD,240,120,30,%d>" load/credits object: allocates 0x1B8 bytes at
// D_882348B0 and fills a display-list head, four rounded random values, a formatted string at
// +0x54, a palette/sprite block via Text_FormatString at +0x94, and a callback record whose
// func_88004804 result indexes the 0x4C-stride table D_8800ED50. Each rounded value is
// (draw * K / 60) + bias, truncated to s32, where bias is +0.5 or -0.5 by the sign of a
// second draw, giving round-to-nearest for K = 19, 7, 3, 6 and 30 (the last one at +0x1AD
// goes through Credits_RandomRange).
//
// The format string is passed as a plain literal, not as a named array. Retail keeps two
// copies of it in this object's .rodata (0x882343E0 from the func_882291A4 chunk and
// 0x882343FC from this function, each 4-byte aligned, 0x1C bytes apart); a literal inside the
// function reproduces that whether func_882291A4 is GLOBAL_ASM or C. Once func_882291A4 is C,
// a `const char D_882343FC[] = ...` definition would duplicate its already-emitted literal
// and shift .rodata by 0x20.
//
// FAKE: the four live values use separate 8-byte structs named d, c, b, a, declared in that
// reverse order. IDO hands stack slots out by declaration order, so the order is what puts
// a.draw at 0x5c and leaves 0x58 untouched. Declaring them a, b, c, d scores 234 and moves
// both slots (lw t1,0x88(sp) becomes lw t1,0x78(sp)).
// FAKE: `struct { f32 x; } e;` is never read in the emitted code (no instruction touches
// 0x58); it exists to reserve the 0x58 slot at the arena bottom. Writing the a-term inline
// instead, with no e and no a-term new_var, shrinks the frame to 0x70 and scores 285.
// FAKE: `new_var` feeds the a-term product at 0x5c; writing `(19.0f * ((f32) a.raw))` inline
// scores 285 (same variant as above), and `(7.0f * ((f32) b.raw))` inline in the b-term
// scores 850.
// FAKE: the `* 1.0f` factors on b.spread, c.spread and d.spread fix IDO's operand order for
// add.s (retail emits `add.s $ft5,$ft2,$ft4`, bias first). Dropping one scores 100 (b, which
// is the pre-fix intermediate's score too), 650 (c), 40 (d, both uses: the 6/60 term and the
// 30/60 term handed to Credits_RandomRange), and 770 with all three dropped.
// The struct tag `_PermuterAnon1` is a placeholder name with no known meaning.


void func_882295E4(s16 arg0, s16 arg1, LabWindowCallback arg2)
{
  u8 i;
  struct _PermuterAnon1
  {
    s32 raw;
    f32 spread;
  } d;
  struct _PermuterAnon1 c;
  struct _PermuterAnon1 b;
  struct _PermuterAnon1 a;
  struct { f32 x; } e;
  f32 new_var;
  D_882348B0 = Util_Malloc(sizeof(*D_882348B0)); // PORT: was 0x1B8
  for (i = 0; i < 3; i++)
  {
    D_882348B0->choices[i] = Text_GetString(0x27, i + 4);
  }

  func_88002AA8(&D_882348B0->body.text, 0, D_882348B0->choices, 3, 8, 1, 6, 0, 0, 0, 0, 0, 0, D_88006020);
  a.raw = Display_GetRefreshRate();
  a.spread = (((((f32) Display_GetRefreshRate()) * 19.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);
  b.raw = Display_GetRefreshRate();
  b.spread = (((((f32) Display_GetRefreshRate()) * 7.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);
  new_var = (f32) a.raw;
  e.x = (19.0f * new_var) / 60.0f;
  c.raw = Display_GetRefreshRate();
  c.spread = (((((f32) Display_GetRefreshRate()) * 3.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);
  d.raw = Display_GetRefreshRate();

  d.spread = (((((f32) Display_GetRefreshRate()) * 6.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);

  new_var = (f32) b.raw;

  func_88000288(&D_882348B0->blink, 0, 0xFF, 0x1E, (s32) (a.spread + e.x), (s32) ((b.spread * 1.0f) + ((7.0f * new_var) / 60.0f)), (s32) ((c.spread * 1.0f) + ((3.0f * ((f32) c.raw)) / 60.0f)), (s32) ((d.spread * 1.0f) + ((6.0f * ((f32) d.raw)) / 60.0f)));

  sprintf(D_882348B0->format, "<COL1,LOAD,240,120,30,%d>", D_882348B0->blink.value);
  func_8004C54C(0x47, D_882348B0->format);
  D_882348B0->body.heading[0] = Text_FormatString(D_882348B0->headingBuffer, 0x100, 0x27, 1);
  D_882348B0->body.align = 0;
  D_882348B0->body.font = 4;
  D_882348B0->body.spacingX = 1;
  D_882348B0->body.spacingY = 4;

  D_882348B0->window = &D_8800ED50[func_88004804(&D_882348B0->body, 2, arg0, arg1, 4, 1, 0xDC, 0xDC, 0xB4, &func_882291A4, (s32 *) func_882295BC, func_88229110, func_88229138, 0, 0)];
  D_880068B4 = 0;
  D_882348B0->onConfirm = arg2;

  d.raw = Display_GetRefreshRate();
  d.spread = (((((f32) Display_GetRefreshRate()) * 30.0f) / 60.0f) > 0.0f) ? (0.5f) : (-0.5f);

  D_882348B0->unk_1AD = Credits_RandomRange((u32) ((s32) ((d.spread * 1.0f) + ((30.0f * ((f32) d.raw)) / 60.0f))));

  D_882348B0->unk_1AE = 0;
  D_882348B0->unk_1AF = 0;
  D_882348B0->unk_1B0 = 0;
  D_882348B0->unk_1B1 = -1;
}
