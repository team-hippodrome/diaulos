#include "global.h"
#include "fragment34.h"
#include "47580.h"
#include "3280.h"
#include "3A00.h"
#include "615D0.h"
#include "dp_intro.h"
#include "641E0.h"
#include "44E70.h"
#include "3E40.h"
#include "fragments/lab_ui_support/fragment37.h"
#include "36300.h"
#include "35D40.h"
#include "C180.h"
#include "controller.h"
#include "fragment30_globals.h"


extern u8 D_8850D6D8;
u8 *func_88500CF0(u8 arg0) {
    typedef struct {
        u8 data[US_JP(0x58, 0x54)];
    } Item;
    typedef struct {
        Item items[30];
        u8 padA50[0x24];
    } Row;
    typedef struct {
        u8 pad0000[0xC88];
        s8 itemIndex;
        s8 rowIndex;
        u8 pad0C8A[6];
        Row rows[1];
    } State;
    State *state;

    state = (State *)((arg0 * US_JP(0xA960, 0xA258)) + &D_8850D6D8);
    return (u8 *)&state->rows[state->rowIndex].items[state->itemIndex];
}

extern u8 *Icon_LoadForPokemon(u8 *dst, s32 id, u8 *src);

// Row arg0 of the current group (byte 0x0A of *D_8850D6D0) holds a count byte followed by
// 0x58-byte entries. Each entry is passed to Icon_LoadForPokemon with a destination that starts at
// the buffer selected by byte 0x11 (word table at +0x14) and advances 0xC80 per entry; byte
// 0x11 is then toggled to select the other buffer.
void func_88500D60(s8 arg0) {
    u8 *group;
    u8 *entry;
    u8 *dst;
    s32 i;

    group = D_8850D6D0->side * 0xA960 + arg0 * 0xA74 + 0xC8C + &D_8850D6D8;
    do {} while (0); // FAKE: diff score 40 without it.
    entry = group + 4;
    dst = D_8850D6D0->decoded[D_8850D6D0->bufferNext];
    for (i = 0; i < group[0]; i++) {
        Icon_LoadForPokemon(dst, entry[0], entry);
        dst += 0xC80;
        entry += US_JP(0x58, 0x54);
    }
    D_8850D6D0->bufferNext ^= 1;
}

s8 func_88500E4C(void) {
    s8 index;
    s8 result;

    index = D_8850D6D0->listSelected; // PORT: Fragment34State fields (the decomp overlaid a struct at N64 offsets)
    if (index >= D_8850D6D0->listCount) {
        result = 0;
    } else {
        result = D_8850D6D0->list[index + 1];
    }
    return result;
}

extern void func_88004990(u8, s32);
void func_88500E80(void) {
    D_8850D6D0->window0->window.frameVisible = 1;
    D_8850D6D0->window1->window.frameVisible = 1;
    func_88004990(D_8850D6D0->window0->id, 0);
    func_88004990(D_8850D6D0->window1->id, 0);
    D_880068B8 = 1;
}

void func_88500EF4(void) {
    D_8850D6D0->window1->window.drawEnabled = 0;
}

extern void func_880002F4(u8 *, s16);
void func_88500F08(void) {
    D_8850D6D0->window1->window.drawEnabled = 1;
    func_880002F4((u8 *)&D_8850D6D0->envelope74, (s32)(13.0f * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * 13.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)) + (s32)(10.0f * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * 10.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)) + (s32)(5.0f * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * 5.0f / 60.0f > 0.0f) ? 0.5f : -0.5f)));
}

extern void func_8000612C(void);
void func_885010EC(void) {
    typedef struct {
        s32 words[0x320];
    } CopyRecord;
    u8 *state;

    state = (D_8850D6D0->side * 0xA960) + &D_8850D6D8;
    func_8000612C();
    D_8850D6D0->window1->window.updateEnabled = 1;
    D_8850D6D0->unk_64 = 1;
    if (D_88804058 != 0) {
        state[1] = 1;
        *(CopyRecord *)(state + 8) = *(CopyRecord *)((*(s8 *)(state + 0xC88) * 0xC80) + D_8850D6D0->decoded[D_8850D6D0->bufferShown]);
        func_88500E80();
    } else {
        state[1] = 0;
    }
}


extern s32 func_88802DCC(s32 arg0, u8* arg1, void (*arg2)(void), void (*arg3)(void),
                        void (*arg4)(void), void* arg5, u8 arg6, u8 arg7);

void func_885011EC(u8* arg0) {
    func_88802DCC(3, arg0, func_88500EF4, func_885010EC, func_88500F08, NULL, 0, 2);
    D_8850D6D0->window1->window.updateEnabled = 0;
    D_8850D6D0->window1->window.frameVisible = 1;
    D_8850D6D0->window0Timer = 2;
    D_8850D6D0->unk_64 = 0;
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

/* PORT: Text_GetString is declared in port_types.h */                         /* extern */
void LabPC_OpenMessageDialog(s8 *title,s16 x,s16 y,s32 style,u8 red,u8 green,u8 blue,u8 delay,u8 kind,s32 *done,s32 *cancel,s32 *extra,void (*callback)(void)); /* extern */ // PORT: as defined in game/src/fragments/lab_widget_tree/fragment38_1D8990.c

void func_88501274(s16 arg0) {
    LabPC_OpenMessageDialog(Text_GetString(0x34, arg0), 0x141, 0x108, 4, 0xFF, 0xAA, 0x8C, 0, 2, &D_8850D6D0->window1->window.updateEnabled, &D_8850D6D0->dialogCancel, &D_88000E4C, func_8000612C);
}
s32 func_8850130C(u8 *arg0, s32 arg1, s32 arg2) {
    s32 result = 0;
    s32 index = 0;

    if (*arg0 == 252) {
        result = 1;
    } else {
        do {
            if (arg0[index + 2] == 0) {
                if (index == 0) {
                    result = 1;
                }
                break;
            }
            if (arg0[index + 2] == 165 || arg0[index + 2] >= 252) {
                result = 1;
                break;
            }
            index++;
        } while (index != 4);
    }
    return result;
}

extern u8 D_8850D6D8;
u8 *func_88500CF0(u8 arg0);


s32 func_88501380(void) {
    s32 result = 0;
    u32 i;
    u32 j;
    u8 counts[2];
    Record blocks[2][6];

    if (D_8850E361 == 0 || D_88518CC1 == 0) {
        for (i = 0; i < 2; i++) {
            counts[i] = ((u8 *)&D_8850D6D8)[i * US_JP(0xA960, 0xA258) + 0xC8C];
            _bcopy((u8 *)&D_8850E368 + i * US_JP(0xA960, 0xA258), blocks[i],
                   counts[i] * sizeof(Record));
        }
        for (i = 0; i < 2; i++) {
            if (((s8 *)&D_8850D6D8)[i * US_JP(0xA960, 0xA258) + 0xC89] == 0) {
                blocks[i][((s8 *)&D_8850D6D8)[i * US_JP(0xA960, 0xA258) + 0xC88]] =
                    *(Record *)func_88500CF0(1 - i);
            }
        }
        for (i = 0; i != 2; i++) {
            Record *rec;
            if (!result) {
                if (counts[i] == 0) {
                    result = 1;
                }
                rec = blocks[i];
                j = 0;
                for (; j < counts[i]; j++, rec++) {
                    if (!(rec->flags & 1) && rec->kind != 0) {
                        break;
                    }
                }
                if (j == counts[i]) {
                    result = 1;
                }
            }
        }
    }
    return result;
}

extern u8 D_8850D6D8;

extern s32 fragment29_main(u8);
extern void Audio_PlayCue(s32, ...);
extern u8 *func_88500CF0(u8);
extern s32 func_8850130C(u8 *, s32, s32);
extern void func_88501274(s16);
extern void func_88500D60(s8);
void func_88002640(Fragment29Node *arg0); // PORT: as in fragment29.h (the N64 call also passed &D_80087200 in a1, unused)
void func_880024FC(Fragment29Node *node, s8 *selection, u8 count, u16 period, u16 step, u16 alternate, s16 enabled, s8 repeat, s32 sound); // PORT: as in fragment29.h
extern void func_880002F4(u8 *, s16);


void func_88501570(void) {
    s8 old30;
    s16 old56;
    u8 *state;
    u8 id;
    s32 ready;
    s16 next;
    s16 old[3];
    // Row is 0x58-byte items at 0x0, State selects one with rowIndex/itemIndex at 0xC88/0xC89;
    // same layout as the Item/Row/State typedefs in func_88500CF0.
    typedef struct {
        u8 data[US_JP(0x58, 0x54)];
    } Item;
    typedef struct {
        Item items[30];
        u8 padA50[0x24];
    } Row;
    typedef struct {
        u8 pad0000[0xC88];
        s8 itemIndex;
        s8 rowIndex;
        u8 pad0C8A[6];
        Row rows[1];
    } State;
    if ((D_8850D6D0->window0Timer != 0) || (D_8850D6D0->window1Timer != 0)) {
        if (D_8850D6D0->window0Timer != 0) {
            D_8850D6D0->window0Timer -= 1;
            if (D_8850D6D0->window0Timer == 0) {
                D_8850D6D0->window1->window.frameVisible = 0;
            }
        }
        if (D_8850D6D0->window1Timer != 0) {
            D_8850D6D0->window1Timer -= 1;
            if (D_8850D6D0->window1Timer == 0) {
                D_8850D6D0->window0->window.frameVisible = 0;
            }
        }
    } else {
        old30 = D_8850D6D0->listSelected;
        old56 = D_8850D6D0->listScroll.phase;
        state = (D_8850D6D0->side * 0xA960) + (&D_8850D6D8);
        // FAKE: D_8850D6D0 tested against itself; no side effect, the dead branch only changes
        // register allocation (diff score 60 without it).
        if (D_8850D6D0 && D_8850D6D0) {
        }
        id = D_8850D679[(*((s8 *) state)) * 0x14];
        ready = (D_88804054 == 0) && (fragment29_main(id) == 0);
        if ((D_8850D6D0->listScroll.phase) == 0) {
            if ((*((u16 *) ((u8 *)D_80087200 + 8))) & 0x4000) {
                Audio_PlayCue(3, &D_80087200, &D_8850D6D0, state);
                func_88500E80();
            } else if ((*((u16 *) ((u8 *)D_80087200 + 8))) & 0x8000) {
                *((s8 *) (state + 0xC88)) = ((D_8850D6D0->cursorY) * 6) + (D_8850D6D0->cursorX);
                // FAKE: comma expression ((0, 0x31)) in place of the addend 0x31 (diff score 10
                // without it).
                *((s8 *) (state + 0xC89)) = (s8)D_8850D6D0->list[D_8850D6D0->listSelected];
                // FAKE: comma expression ((0, 0xC8C)) in place of the addend 0xC8C (diff score 10
                // without it).
                if ((*((s8 *) (state + 0xC88))) >= ((s32) (*((u8 *) ((state + ((*((s8 *) (state + 0xC89))) * 0xA74)) + ((0, 0xC8C))))))) {
                    Audio_PlayCue(5, &D_80087200, &D_8850D6D0, state);
                } else {
                    next = -1;
                    if (func_8850130C(func_88500CF0(D_8850D6D0->side), *((s8 *) (state + 0xC89)), id) != 0) {
                        next = 0x1D;
                    } else if ((((D_8850D6D0->side == 1) && (ready != 0)) && (D_8850E361 != 0)) && (Item_IsMail(func_88500CF0(1)[1]) != 0)) {
                        next = 0x1B;
                    } else if ((D_8850D6D0->side == 1) && (func_88501380() != 0)) {
                        next = 0x1C;
                    } else {
                        Audio_PlayCue(0x90);
                        func_885011EC((u8 *) &((State *) state)->rows[(*((s8 *) (state + 0xC89)))].items[(*((s8 *) (state + 0xC88)))]);
                    }
                    if (next != (-1)) {
                        func_88501274(next);
                    }
                }
            } else {
                old[0] = D_8850D6D0->cursorX;
                old[1] = D_8850D6D0->cursorY;
                if ((*((u16 *) ((u8 *)D_80087200 + 0xC))) & 0x800) {
                    D_8850D6D0->cursorY -= 1;
                    if ((D_8850D6D0->cursorY) < 0) {
                        D_8850D6D0->cursorY = 4;
                    }
                } else if ((*((u16 *) ((u8 *)D_80087200 + 0xC))) & 0x400) {
                    D_8850D6D0->cursorY += 1;
                    if ((D_8850D6D0->cursorY) >= 5) {
                        D_8850D6D0->cursorY = 0;
                    }
                }
                if ((*((u16 *) ((u8 *)D_80087200 + 0xC))) & 0x200) {
                    D_8850D6D0->cursorX -= 1;
                    if ((D_8850D6D0->cursorX) < 0) {
                        D_8850D6D0->cursorX = 5;
                    }
                } else if ((*((u16 *) ((u8 *)D_80087200 + 0xC))) & 0x100) {
                    D_8850D6D0->cursorX += 1;
                    if ((D_8850D6D0->cursorX) >= 6) {
                        D_8850D6D0->cursorX = 0;
                    }
                }
                if ((old[0] != (D_8850D6D0->cursorX)) || (old[1] != (D_8850D6D0->cursorY))) {
                    Audio_PlayCue(1, &D_80087200, &D_8850D6D0, state);
                }
            }
        }
        if (((D_8850D6D0->listScroll.phase) != 0) || (!((*((u16 *) ((u8 *)D_80087200 + 8))) & 0xC000))) {
            if (((D_8850D6D0->listCount) == 0) || ((D_8850D6D0->unk_84) == 0)) {
                if ((*((u16 *) ((u8 *)D_80087200 + 8))) & 0x30) {
                    Audio_PlayCue(5, &D_80087200);
                }
            } else {
                func_88002640(&D_8850D6D0->listScroll);
                if ((old56 == 0) && ((D_8850D6D0->listScroll.phase) != 0)) {
                    if ((D_8850D6D0->listScroll.mode) != 0x10) {
                        // FAKE: D_8850E361 tested twice in one condition; dead branch (diff score 15
                        // without it).
                        if ((!D_8850E361) && (!D_8850E361)) {
                        }
                        if ((D_8850D6D0->listScroll.mode) == 0x20) {
                            // FAKE: comma expression ((0, 0x31)) in place of the addend 0x31 (diff
                            // score 10 without it).
                            func_88500D60((s8)D_8850D6D0->list[D_8850D6D0->listSelected]);
                        }
                    } else {
                        func_88500D60(func_88500E4C());
                    }
                } else if ((old56 != 0) && ((D_8850D6D0->listScroll.phase) == 0)) {
                    func_880002F4((u8 *)&D_8850D6D0->envelope74, 0);
                }
                if (old30 != (D_8850D6D0->listSelected)) {
                    D_8850D6D0->bufferShown ^= 1;
                }
            }
        }
    }
}





extern s16 Envelope_Advance(u8 *);
extern s32 GbSave_GetRecordCapacity(s32);
extern void func_88002C2C(u8, u8, u8);
extern s32 Texture_LoadBlock(u8 *arg0);// PORT: as defined in game/src/4CC20.c
extern s32 Texture_GetWidth(u16 *arg0);// PORT: as defined in game/src/4CC20.c
extern void func_88000808(u8, s16, s16, s32, s32);
extern s32 Gfx_SetScissorRect(Gfx **, s16, s16, s16, s16);
extern void func_88001144(s16, s16, s16, s16, s32);
extern s32 func_880007B0(u8 *);
extern void func_88002BA0(u8, u8, u8);
extern s32 Texture_LoadMultiBlock(u8 *arg0, s32 arg1, s32 arg2);// PORT: as defined in game/src/4CC20.c
extern void func_88002EC0(s16, s16, u16, u16, u8);
// PORT: Texture_Draw is declared in port_types.h
extern s32 TextureFont_Begin(s32, s32);
extern void TextureFont_SetSpacing(s32);
extern void TextureFont_Printf(s32 x, s32 y, s32 alignment, const char *format, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
extern void Icon_Draw(s32, s32, u8 *, s32, s32);
extern u8 *func_88000308(Color_RGBA8 *, s16);
extern void func_88000488(u8 *, s32);
extern s32 Font_DrawString(u8 *state, s32 x, s32 y, const char *text, s32 draw);// PORT: as defined in game/src/47580.c
extern s32 func_80064474(s32, s32);
extern void func_880009A8(s32, s16, s16, s16, s16, s16, s16);


/* Accessors for the state block at D_8850D6D0. */
#define ST D_8850D6D0
/* Row selected on the current side: list[listSelected] (N64 bytes 0x31 + byte 0x30). PORT: typed; the N64-offset
 * view read pointer bytes of the host struct, a random row (crashed now and then in the trade's box grid). */
#define CUR_SEL (ST->list[ST->listSelected])
/* Mixes a and b by env / 255 (env = 255 gives a). */
#define LERP(a, b) ((f32)((a) * env + (b) * (255 - env)) / 255.0f)
/* Rounds to the nearest integer, halves away from zero. */
#define RND8(x) ((s32)((x) + (((x) > 0.0f) ? 0.5f : -0.5f)))
/* Converts a duration in 60 Hz frames to Display_GetRefreshRate's frame rate, rounding to nearest. */
#define FRAMES_AT_60HZ(n) \
    ((s32)((f32)(n) * Display_GetRefreshRate() / 60.0f + ((Display_GetRefreshRate() * (f32)(n) / 60.0f > 0.0f) ? 0.5f : -0.5f)))
/* Sets the fill color for the following rectangles. */
#define FILL(c) do { gDPPipeSync(D_800D0510++); gDPSetFillColor(D_800D0510++, c); } while (0)

/* Draws the box grids for one or two rows, the tab bar, the record icons and labels, and the cursor. */
void func_88501AE8(void) {
    u32 i;
    u32 j;
    s32 col;
    u8 *e;
    s32 nrows;
    s32 found;
    s16 xoff;
    s16 x;
    s16 y;
    u8 k;
    s8 sel[2];
    u8 *rowp[2];
    u8 *d;
    Color_RGBA8 color;
    u32 v;
    u8 env;
    Fragment34BoxGroup *base;

    env = Envelope_Advance(&D_8850D6D0->envelope74);
    base = (Fragment34BoxGroup *)(D_8850D6D0->side * 0xA960 + &D_8850D6D8);
    sel[0] = CUR_SEL;
    rowp[0] = &base->rows[sel[0]].count;
    if (D_8850D6D0->listScroll.phase == 0) {
        nrows = 1;
    } else {
        sel[1] = func_88500E4C();
        rowp[1] = &base->rows[sel[1]].count;
        nrows = 2;
    }

    if (D_8850D6D0->window0Timer != 0) {
        gSPDisplayList(D_800D0510++, D_80094E38);
        func_88002C2C(0xE6, 0xFF, 0xF0);
        Texture_LoadBlock(D_8800ECC4);
        GfxRect_DrawTextured(56, 78, 527, 34, 0, 0,
                             (s32)(1024.0f * (f32)Texture_GetWidth(D_8800ECC4) / 527.0f + ((1024.0f * (f32)Texture_GetWidth(D_8800ECC4) / 527.0f > 0.0f) ? 0.5f : -0.5f)),
                             0, 0);
    }

    if (D_8850D6D0->window1Timer != 0) {
        gSPDisplayList(D_800D0510++, D_80094E00);
        func_88000808(D_8850D679[base->id * 20], (s16)(D_8850D6D0->side * 273 + 62), 42, 0, 0x200000);
        gSPDisplayList(D_800D0510++, D_80094F50);
    }
    gSPDisplayList(D_800D0510++, D_80094DE0);
    Gfx_SetScissorRect(&D_800D0510, 56, 112, 527, 335);

    col = 0;
    xoff = 0;
    for (; col != nrows; col++, xoff += 527) {
        e = rowp[col] + 4;
        k = 0;
        FILL(0x09A909A9);
        found = 0;
        for (j = 0, y = 115; j < 5; j++, y += 66) {
            x = xoff - D_8850D6D0->listScroll.phase + 59;
            for (i = 0; i < 6; i++, x += 87) {
                if (found == 0) {
                    if ((sel[col] == 0 && GbSave_GetRecordCapacity(32) == k) || (sel[col] != 0 && k == ST->capacity /* PORT: typed (N64 byte 0x2C) */)) {
                        gDPPipeSync(D_800D0510++);
                        gDPSetFillColor(D_800D0510++, 0x39CF39CF);
                        found = 1;
                    } else if (D_8850D6D0->unk_80 != 0) {
                        gDPPipeSync(D_800D0510++);
#ifndef VERSION_JP
                        if (k >= rowp[col][0]) {
                            gDPSetFillColor(D_800D0510++, 0x09A909A9);
#else
                        if (k == rowp[col][0]) {
                            gDPSetFillColor(D_800D0510++, 0x09A909A9);
                            found = 1;
#endif
                        } else if (func_880007B0(e) == 0 || Item_IsMail(e[1]) != 0) {
                            gDPSetFillColor(D_800D0510++, 0x50075007);
                        } else {
                            gDPSetFillColor(D_800D0510++, 0x09A909A9);
                        }
                    }
                }
                func_88001144(x, y, 86, 65, 0x300000);
                k++;
                e += US_JP(0x58, 0x54);
            }
        }
    }
    col = 0;
    xoff = 0;

    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x7D3F7D3F);
    for (; col != nrows; col++, xoff += 527) {
        x = 145 - D_8850D6D0->listScroll.phase + xoff;
        for (i = 0; i < 5; i++, x += 87) {
            func_88001144(x, 115, 1, 329, 0x300000);
        }
        y = 180;
        x = xoff - D_8850D6D0->listScroll.phase + 59;
        for (j = 0; j < 4; j++, y += 66) {
            func_88001144(x, y, 521, 1, 0x300000);
        }
    }
    col = 0;
    xoff = 0;

    Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x7D3F7D3F);
    for (i = 0, x = D_8850D6D0->layout[4]; i < D_8850D6D0->unk_2D; i++, x += 24) {
        gDPFillRectangle(D_800D0510++, x, 85, x, 104);
    }
    i = 0;
    gDPPipeSync(D_800D0510++);
    gDPSetFillColor(D_800D0510++, 0x09A909A9);
    gDPFillRectangle(D_800D0510++, D_8850D6D0->layout[6], 85, D_8850D6D0->layout[7] + D_8850D6D0->layout[6] - 1, 104);
    gSPDisplayList(D_800D0510++, D_80094D90);

    if (D_8850D6D0->listScroll.phase == 0 && (s8)D_8850D6D0->listSelected == 0) {
        color.r = RND8(LERP(255, 0));
        color.g = RND8(LERP(255, 140));
        color.b = RND8(LERP(0, 100));
    } else {
        Color_SetRGB(&color, 0, 0x8C, 0x64);
    }
    gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, 255);
    gDPFillRectangle(D_800D0510++, 95, 85, D_8850D6D0->layout[3] + 95, 105);

    x = D_8850D6D0->layout[5];
    for (i = 0; i < D_8850D6D0->unk_2D; i++, x += 24) {
        if (i >= D_8850D6D0->rowCount || base->rows[i + 1].count == 0) {
            Color_SetRGB(&color, 0x46, 0x46, 0x46);
        } else if (D_8850D6D0->listScroll.phase == 0 && i + 1 == CUR_SEL) {
            color.r = RND8(LERP(255, 0));
            color.g = RND8(LERP(255, 70));
            color.b = RND8(LERP(0, 130));
        } else {
            Color_SetRGB(&color, 0, 0x46, 0x82);
        }
        gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, 255);
        gDPFillRectangle(D_800D0510++, x, 85, x + 23, 105);
    }
    i = 0;

    gSPDisplayList(D_800D0510++, D_80094E38);
    Texture_LoadBlock((u8 *)D_8850D6D0->texture28);
    GfxRect_DrawTextured(D_8850D6D0->layout[10], 87, D_8850D6D0->texture28[0], D_8850D6D0->texture28[1], -16, -16, 1024, 1024, 0);
    func_88002BA0(0xFF, 0xFF, 0xFF);
    Texture_LoadMultiBlock(D_8800ECC8, 0x180, 2);
    if (D_8850D6D0->window0Timer != 0) {
        func_88002EC0(D_8850D6D0->layout[1], 82, D_8850D6D0->layout[2], 26, 3);
        func_88002EC0(92, 82, D_8850D6D0->layout[0], 26, 3);
        Texture_Draw(64, 83, D_8800ECCC, 0, 0);
        Texture_Draw(D_8850D6D0->layout[8], 83, D_8800ECD0, 0, 0);
    }
    TextureFont_Begin(239, 0);
    TextureFont_SetSpacing(1);
    Texture_LoadMultiBlock(D_8850D6D0->texture20, 0x100, 1);

    x = D_8850D6D0->layout[9] + 4;
    for (i = 0; i < D_8850D6D0->rowCount; i++, x += 24) {
        gDPPipeSync(D_800D0510++);
        if (base->rows[i + 1].count == 0) {
            gDPSetEnvColor(D_800D0510++, 0xA0, 0xA0, 0xA0, 0xFF);
        } else {
            gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
        }
        TextureFont_Printf(x, 88, 1, "%d", i + 1);
    }
    Gfx_SetScissorRect(&D_800D0510, 56, 112, 527, 335);
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xE6, 0xFF, 0xF0, 0xFF);
    for (; col != nrows; col++, xoff += 527) {
        func_88002EC0(56 - D_8850D6D0->listScroll.phase + xoff, 112, 527, 335, 3);
    }
    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xFF, 0xFF, 0xFF);
    Texture_LoadMultiBlock((u8 *)D_8850D6D0->texture24, 0x180, 2);

    for (col = 0, xoff = 0; col != nrows; col++, xoff += 527) {
        k = 0;
        y = 145;
        e = rowp[col] + 4;
        for (j = 0; j < 5; j++, y += 66) {
            x = xoff - D_8850D6D0->listScroll.phase + 73;
            for (i = 0; i < 6; i++, x += 87) {
                if (k == rowp[col][0]) {
                    j = 5;
                    break;
                }
                if ((e[0x1E] & 1) == 0) {
                    GfxRect_DrawTexturedTile(x - 9, y, D_8850D6D0->texture20[0], D_8850D6D0->texture20[1], 0, 0, 1024, 1024, 0, 1);
                    if (e[0] == 0xFC) {
                        for (v = 0; v < 2; v++) {
                            GfxRect_DrawTexturedTile(x + v * 9, y, D_8850D6D0->texture24[0], D_8850D6D0->texture24[1], 0, 0, 1024, 1024, 0, 2);
                        }
                    } else {
                        TextureFont_Printf(x, y, 0, "%d", e[0x1D]);
                    }
                }
                k++;
                e += US_JP(0x58, 0x54);
            }
        }
    }
    col = 0;
    xoff = 0;

    for (; col != nrows; col++, xoff += 527) {
        d = D_8850D6D0->decoded[D_8850D6D0->bufferShown ^ col];
        k = 0;
        y = 119;
        for (j = 0; j < 5; j++, y += 66) {
            x = 100 - D_8850D6D0->listScroll.phase + xoff;
            for (i = 0; i < 6; i++, x += 87) {
                if (k == rowp[col][0]) {
                    j = 5;
                    break;
                }
                Icon_Draw(x, y, d, 0, 0);
                k++;
                d += 0xC80;
            }
        }
    }

    gDPPipeSync(D_800D0510++);
    gDPSetEnvColor(D_800D0510++, 0xFF, 0xAA, 0x00, 0xFF);
    Texture_LoadBlock(D_8850D6D0->texture1C);
    for (col = 0, xoff = 0; col != nrows; col++, xoff += 527) {
        k = 0;
        y = 125;
        e = rowp[col] + 4;
        for (j = 0; j < 5; j++, y += 66) {
            x = 82 - D_8850D6D0->listScroll.phase + xoff;
            for (i = 0; i < 6; i++, x += 87) {
                if (k == rowp[col][0]) {
                    j = 5;
                    break;
                }
                if ((e[0x1E] & 1) == 0 && e[1] != 0) {
                    GfxRect_DrawTextured(x, y, D_8850D6D0->texture1C[0], D_8850D6D0->texture1C[1], 0, 0, 1024, 1024, 0);
                }
                k++;
                e += US_JP(0x58, 0x54);
            }
        }
    }

    gSPDisplayList(D_800D0510++, D_80094F50);
    Font_ResetDrawState();
    D_8850D6D0->unk_60 = 0;
    if (D_8850D6D0->unk_64 == 0) {
        func_880002F4((u8 *)&D_8850D6D0->envelope68, (s16)(FRAMES_AT_60HZ(5) +
                                      // FAKE: the comma only changes the stack slot of the rounding term
                                      (s32)((f32)8 * Display_GetRefreshRate() / 60.0f + (((0, (f32)8) * Display_GetRefreshRate() / 60.0f > 0.0f) ? 0.5f : -0.5f)) +
                                      FRAMES_AT_60HZ(30)));
    }
    func_88000308(&color, (s16)Envelope_Advance(&D_8850D6D0->envelope68));
    gDPSetPrimColor(D_800D0510++, 0, 0, color.r, color.g, color.b, 255);
    Font_SetActive(4, 1);

    for (col = 0, xoff = 0; col != nrows; col++, xoff += 527) {
        k = 0;
        y = 160;
        e = rowp[col] + 4;
        for (j = 0; j < 5; j++, y += 66) {
            x = 64 - D_8850D6D0->listScroll.phase + xoff;
            for (i = 0; i < 6; i++, x += 87) {
                if (k == rowp[col][0]) {
                    j = 5;
                    break;
                }
                if (x >= -100 && x < 640) {
                    if (func_880007B0(e) == 0) {
                        func_88000488((u8 *)&D_8850D6D0->unk_60, 1);
                    }
                    Font_DrawString(D_8800687C, x, y, e + 0x34, 1);
                    func_88000488((u8 *)&D_8850D6D0->unk_60, 0);
                    if ((e[0x1E] & 1) == 0 && e[0] != 0xFC) {
                        v = func_80064474(e[0], *(u16 *)(e + 0x16));
                        if (v != 0) {
                            v &= 0xFF;
                            Font_DrawString(D_8800687C, x + 1, y - 35, (u8 *)Text_GetString(38, v - 1), 1);
                        }
                    }
                }
                k++;
                e += US_JP(0x58, 0x54);
            }
        }
    }

    Gfx_SetScissorRect(&D_800D0510, 0, 0, 640, 480);
    if (D_8850D6D0->listScroll.phase == 0) {
        Font_PrintfAligned(D_8850D6D0->layout[11], 87, 1, (char *)base->rows[CUR_SEL].name);
    }
    if (D_8850D6D0->window1Timer != 0) {
        Font_PrintfAligned(D_8850D6D0->side * 273 + 190, 47, 0, "%s %05d", (char *)Text_GetString(13, 9), // PORT: was (s32), truncating the string
                      *(u16 *)(D_8850D67C + base->id * 20));
        Font_SetActive(8, 1);
        Font_DrawString(D_8800687C, D_8850D6D0->side * 273 + 88, 43, &D_8850D678[base->id * 20 + 6], 1);
    }
    Font_EndDraw();
    if (D_8850D6D0->listScroll.phase == 0) {
        func_880009A8(D_8850D6D0->window1->window.updateEnabled, D_8850D6D0->cursorX * 87 + 59, D_8850D6D0->cursorY * 66 + 115, 86, 65, 0, 0);
    }
}

extern s32 func_88504E94(u8);
extern s32 fragment29_main(u8);
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern s32 Font_SetItemGroupAsset(s32 index, void *asset, void *callback, s32 arg3); // PORT: pointers (47580.h)

// Picks the value passed to func_88501274: 26 after clearing the word at
// D_8850D6D0 + 0x84, or 25 after passing a value mapped from the byte
// D_8850D679[func_88504E94(1 - D_8850D6D0->side) * 20] to ResourceManager_GetTexture and
// Font_SetItemGroupAsset; otherwise calls func_8000612C. Always clears D_880068B8.
void func_88503644(void) {
    s16 next = -1;
    u8 id = D_8850D679[func_88504E94(D_8850D6D0->side) * 20];
    s32 ready = (D_88804054 == 0);
    s32 param;

    if (ready) {
        ready = (fragment29_main(id) == 0);
    }
    if (D_8850D6D0->side == 1 && ready && Item_IsMail(func_88500CF0(0)[1])) {
        D_8850D6D0->unk_84 = 0;
        next = 26;
    } else if (D_88804054 != 0 && fragment29_main(id) == 0) {
        switch (D_8850D679[func_88504E94(1 - D_8850D6D0->side) * 20]) {
            case 1:
                param = 5;
                break;
            case 2:
                param = 4;
                break;
            case 3:
                param = 1;
                break;
            case 4:
                param = 7;
                break;
            case 5:
                param = 3;
                break;
            case 6:
                param = 6;
                break;
            default:
                param = 2;
                break;
        }
        Font_SetItemGroupAsset(0, ResourceManager_GetTexture(56, param), 0, 0);
        next = 25;
    } else {
        func_8000612C();
    }
    if (next != -1) {
        func_88501274(next);
    }
    D_880068B8 = 0;
}

// PORT: Util_Free is declared in port_types.h
// PORT: main_pool_pop_state is declared in main_pool.h

void func_885037EC(void) {
    D_880068B4 = 1;
    Util_Free(D_8850D6D0);
    func_888002DC();
    main_pool_pop_state(0x50495550);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: Util_Malloc is declared in port_types.h

extern s32 GbSave_GetRecordCapacity(s32);
// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
extern s32 ResourceManager_LoadTextureFile(s32);
extern void GbSave_GetBoxName(s32, s32, u8 *);
extern s8 *HAL_Strcpy(s8 *arg0, s8 *arg1);// PORT: as defined in game/src/C180.c
extern u8 *func_88000578(u8 *, u8);
extern void func_88000288(u8 *, s16, s32, s32, s32, s32, s32, s32);


/* Allocates the 0xA4-byte state at D_8850D6D0 for slot arg0. Reads the arg1 deck records (group 0
   and D_8850D6D0->rowCount more) into the slot's 0xA960-byte block at D_8850D6D8, then creates the two
   0x4C-byte D_8800ED50 nodes stored at D_8850D6D0[0] and [4]. */
void func_88503830(u8 arg0, s8 arg1) {
    void *poolState; // PORT: was s32
    u8 *group;
    s32 i;
    u8 *record;
    s32 node;
    u8 capacity;
    s32 unused; // FAKE: unused, reserves the stack slot between capacity and color.
    u8 color[4];

    main_pool_push_state(0x50495550);
    func_88800020();
    D_8850D6D0 = Util_Malloc(sizeof(*D_8850D6D0)); // PORT: was 0xA4
    D_8850D6D0->side = arg0;
    D_8850D6D0->capacity = GbSave_GetRecordCapacity(33);
    poolState = MainPool_AllocState(main_pool_get_available(), 0);
    D_8850D6D0->decoded[0] = MainPool_AllocAligned(poolState, D_8850D6D0->capacity * 3200, 8);
    D_8850D6D0->decoded[1] = MainPool_AllocAligned(poolState, D_8850D6D0->capacity * 3200, 8);
    MainPool_FinalizeAllocation(poolState);
    ResourceManager_LoadTextureFile(154);
    D_8850D6D0->texture1C = (void *)ResourceManager_GetTexture(154, 0);
    ResourceManager_LoadTextureFile(241);
    D_8850D6D0->texture20 = (void *)ResourceManager_GetTexture(241, 0);
    ResourceManager_LoadTextureFile(243);
    D_8850D6D0->texture24 = (void *)ResourceManager_GetTexture(243, 0);
    ResourceManager_LoadTextureFile(252);
    D_8850D6D0->texture28 = (void *)ResourceManager_GetTexture(252, 0);
    if (Game_GetLanguageMode() == 0) {
        D_8850D6D0->unk_2D = 9;
        D_8850D6D0->layout[0] = 269;
        D_8850D6D0->layout[1] = 442;
        D_8850D6D0->layout[2] = 135;
        D_8850D6D0->layout[3] = 47;
        D_8850D6D0->layout[4] = 142;
        D_8850D6D0->layout[5] = 143;
        D_8850D6D0->layout[6] = 445;
        D_8850D6D0->layout[7] = 129;
        D_8850D6D0->layout[8] = 365;
        D_8850D6D0->layout[9] = 150;
        D_8850D6D0->layout[10] = 99;
        D_8850D6D0->layout[11] = 509;
        switch (D_8850D678[arg1 * 20 + 1]) {
            case 1:
            case 2:
            case 3:
            case 4:
                D_8850D6D0->rowCount = 8;
                break;
            default:
                D_8850D6D0->rowCount = 9;
                break;
        }
    } else {
        D_8850D6D0->unk_2D = 14;
        D_8850D6D0->layout[0] = 365;
        D_8850D6D0->layout[1] = 491;
        D_8850D6D0->layout[2] = 86;
        D_8850D6D0->layout[3] = 23;
        D_8850D6D0->layout[4] = 118;
        D_8850D6D0->layout[5] = 119;
        D_8850D6D0->layout[6] = 494;
        D_8850D6D0->layout[7] = 80;
        D_8850D6D0->layout[8] = 461;
        D_8850D6D0->layout[9] = 126;
        D_8850D6D0->layout[10] = 87;
        D_8850D6D0->layout[11] = 534;
        D_8850D6D0->rowCount = 14;
    }
    group = &D_8850D6D8 + arg0 * US_JP(0xA960, 0xA258);
    group[0] = arg1;
    group[1] = 0;
    group[0xC88] = 0;
    group[0xC89] = 0;
    D_8850D6D0->list[0] = 0;
    D_8850D6D0->listCount = 0;
    group += 0xC8C;
    for (i = 0; i < D_8850D6D0->rowCount + 1; i++) {
        if (i == 0) {
            record = Deck_Open(32, arg1, 0, 0);
            capacity = GbSave_GetRecordCapacity(32);
        } else {
            record = Deck_Open(33, arg1, i - 1, 0);
        }
        if (record != NULL) {
            group[0] = Deck_ReadEntries(group + 4, capacity, record);
            if (i != 0 && group[0] != 0) {
                D_8850D6D0->listCount++;
                D_8850D6D0->list[D_8850D6D0->listCount] = i;
                GbSave_GetBoxName(arg1, i - 1, group + 0xA54);
            }
            Deck_Close(record);
        }
        if (i == 0) {
            capacity = GbSave_GetRecordCapacity(33);
            HAL_Strcpy(group + US_JP(0xA54, 0x9DC), Text_GetString(52, 1));
        }
        group += US_JP(0xA74, 0x9FC);
    }
    D_8850D6D0->listSelected = 0;
    func_880024FC(&D_8850D6D0->listScroll, &D_8850D6D0->listSelected, (u8)(D_8850D6D0->listCount + 1), 527,
                  (s32)(1980.0f / Display_GetRefreshRate() + ((1980.0f / Display_GetRefreshRate() > 0.0f) ? 0.5f : -0.5f)), 0, 48,
                  0, 10);
    D_8850D6D0->bufferShown = 0;
    D_8850D6D0->bufferNext = 0;
    func_88500D60(0);
    func_88000578(color, D_8850D678[arg1 * 20 + 1]);
    // FAKE: the u32 conversion keeps arg0 from being shared with the group address computation.
    node = func_88004804(0, 3, (s16)((u32)arg0 * 273 + 51), 32, 0, 1, color[0], color[1], color[2],
                         (u8 *)&D_88000E4C, (u8 *)&D_88000E4C, (u8 *)&D_88000E4C, (u8 *)&D_88000E4C, 0, 0);
    D_8850D6D0->window0 = &D_8800ED50[node];
    D_8850D6D0->window0->window.targetWidth = 267;
    D_8850D6D0->window0->window.targetHeight = 45;
    node = func_88004804(0, 3, 51, 73, 0, 2, 230, 0xFF, 240, (u8 *)func_88501570, (u8 *)func_88501AE8,
                         (u8 *)func_88503644, (u8 *)func_885037EC, 0, 1);
    D_8850D6D0->window1 = &D_8800ED50[node];
    D_8850D6D0->window1->window.targetWidth = 540;
    D_8850D6D0->window1->window.targetHeight = 382;
    D_8850D6D0->window0Timer = 2;
    D_8850D6D0->window1Timer = 2;
    D_8850D6D0->cursorY = 0;
    D_8850D6D0->cursorX = D_8850D6D0->cursorY;
    D_8850D6D0->unk_64 = 1;
    func_88000288((u8 *)&D_8850D6D0->envelope68, FRAMES_AT_60HZ(5) + FRAMES_AT_60HZ(8) + FRAMES_AT_60HZ(30), 0xFF, 0,
                  FRAMES_AT_60HZ(5), FRAMES_AT_60HZ(8), FRAMES_AT_60HZ(30), FRAMES_AT_60HZ(8));
    func_88000288((u8 *)&D_8850D6D0->envelope74, 0, 0xFF, 0, FRAMES_AT_60HZ(13), FRAMES_AT_60HZ(10), FRAMES_AT_60HZ(5),
                  FRAMES_AT_60HZ(7));
    i = D_88804054 != 0;
    if (i) {
        i = fragment29_main(D_8850D678[arg1 * 20 + 1]) == 0;
    }
    D_8850D6D0->unk_80 = i;
    D_8850D6D0->unk_84 = 1;
    D_880068B4 = 0;
}

#undef FRAMES_AT_60HZ
#undef STATE_S16
