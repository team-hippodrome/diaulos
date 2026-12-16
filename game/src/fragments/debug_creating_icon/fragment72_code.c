#include "global.h"
#include "fragment72.h"
#include "8470.h"
#include "audio_cue_dispatch.h"
#include "36220.h"
#include "3280.h"
#include "44E70.h"
#include "7A50.h"
#include "78D0.h"
#include "3EA20.h"
#include "65820.h"
#include "4CC20.h"
#include "47580.h"
#include "controller.h"
#include "43700.h"
#include "44300.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void Font_DisableTwoCycleTexturing(void);
void Font_EnableTwoCycleTexturing(void);
void Ui_DrawGradientPanel(s32, s32, s32, s32, u8 *, u8 *);
void func_800495BC(s32, s32, const char*, ...);
void func_800495F8(s32, s32, s32, const char*, ...);
void func_800496A4(s32, s32);
void func_8004972C(s32, s32, s32, s32);
void func_800497E4(s32, s32, s32, s32);
void func_800498C4(void);
void func_800499EC(void);
void* func_8004B7A4(s32);
// PORT: func_8004C874 is declared in port_types.h



/* Playback resources used by func_8F400C58 and released by case 3 below. */


/* The state block at 0x8F4020C0 that the other functions reach through
 * D_8F4020C0..D_8F402106. func_8F4009A4 uses this definition: IDO's assembler
 * gives the two pair stores one lui only when the symbol is defined in this file.
 * FAKE: the one-element arrays, indexed by variables in func_8F4009A4, keep IDO
 * from loading the address into a base register. */
/* PORT: the object lived at N64 0x8F4020C0..0x8F402108 and was reached both by the D_8F4020xx names and by raw
 * offsets from D_8F4020C0. Its pointer fields (the load context, the preview, the icon list, the image buffers and
 * the data tables) are host pointers, so it is one host struct here and the old names are macros for its fields. */
typedef struct CreatingIconState {
    s16 mode;       // D_8F4020C0: the menu row, 4 = the model viewer
    s16 species;    // D_8F4020C2
    s16 countdown;  // D_8F4020C4
    s16 pad06;
    struct SceneLoadContext *loadContext; // D_8F4020C8
    ModelPreviewState *preview;           // D_8F4020CC
    PokeIconList44300 *iconList;          // D_8F4020D0
    u8 *image;                            // D_8F4020D4: the 40x40 color image
    u8 *pixels;                           // D_8F4020D8
    u8 *data0;                            // D_8F4020DC
    u8 *data1;                            // D_8F4020E0
    u8 *cur;                              // D_8F4020E4
    s16 sel;                              // D_8F4020E8
    s16 pad4A;
    s16 flags[8];                         // D_8F4020EC..D_8F4020FA
    s16 mode2;                            // D_8F4020FC
    s16 state;                            // D_8F4020FE
    s16 index;                            // D_8F402100
    s16 counter;                          // D_8F402102
    s16 total;                            // D_8F402104
    s16 timer;                            // D_8F402106
} CreatingIconState;
static CreatingIconState sCi;
#define D_8F4020C2 sCi.species
#define D_8F4020C4 sCi.countdown
#define D_8F4020C8 sCi.loadContext
#define D_8F4020CC sCi.preview
#define D_8F4020D0 sCi.iconList
#define D_8F4020D4 sCi.image
#define D_8F4020D8 sCi.pixels
#define D_8F4020E4 sCi.cur
#define D_8F4020E8 sCi.sel
#define D_8F4020EC sCi.flags[0]
#define D_8F4020EE sCi.flags[1]
#define D_8F4020F0 sCi.flags[2]
#define D_8F4020F2 sCi.flags[3]
#define D_8F4020F4 sCi.flags[4]
#define D_8F4020F6 sCi.flags[5]
#define D_8F4020F8 sCi.flags[6]
#define D_8F4020FA sCi.flags[7]
#define D_8F4020FC sCi.mode2
#define D_8F4020FE sCi.state
#define D_8F402100 sCi.index
#define D_8F402102 sCi.counter
#define D_8F402104 sCi.total
#define D_8F402106 sCi.timer

extern s32 func_80042D54(u8 *arg0, u16 arg1);
extern s32 func_80042FBC(void *state, s32 species);

// D_8F4020C0 is the base of an unnamed struct: an s16 at +0x2 and the
// ModelPreview pointer at +0xC whose u16 flags the three masks below clear.
// func_8F401918 in this file reads the same object through a u8 * base.


void func_8F400020(void) {
    s32 i;
    s32 width;
    s32 height;

    for (i = 0; i < 8; i++) {
        sCi.flags[i] = 1;
    }
    switch (sCi.mode) {
    case 0:
        width = 118;
        height = 144;
        sCi.cur = sCi.data0;
        break;
    case 1:
        width = 132;
        height = 105;
        sCi.cur = NULL;
        sCi.flags[4] = 0;
        sCi.flags[6] = 0;
        break;
    case 3:
        width = 80;
        height = 80;
        sCi.cur = sCi.data1;
        break;
    default:
        width = 40;
        height = 40;
        sCi.cur = NULL;
        sCi.flags[4] = 0;
        break;
    }
    sCi.iconList = NULL;
    sCi.preview = ModelPreview_Create(sCi.loadContext, width, height);
    if (sCi.mode == 2) {
        func_80042D54((u8 *)sCi.preview, 0x7BDF);
    }
    sCi.preview->flags &= 0xFFFD;
    sCi.preview->flags &= 0xFEFF;
    if (sCi.mode != 1) {
        sCi.preview->flags &= 0xFFFB;
    }
    func_80042FBC(sCi.preview, sCi.species);
    sCi.sel = 0;
}

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c

void func_8F400198(void) {
    s32 temp_v0;

    temp_v0 = func_800356CC(9);
    Dma_CopyChunks(D_8F4020E4, temp_v0, temp_v0 + 0xBDC);
}


extern s32 func_80042FBC(void *, s32);
extern s32 func_8004B7E0(s32, void *);
extern f32 func_8004B888(s32);
extern s32 func_8004BA34(s32);
extern f32 func_8004BAE8(u8 *, s32);
extern s16 func_8004BB58(u8 *, s32);
extern s32 func_8004BBA8(u8 *, s32, void *);
extern s32 func_8004BC6C(u8 *, s32);
extern void func_8004BCBC(s32, void *);
extern void func_8004BD28(s32, f32);
extern void func_8004BD78(s32, s16);
extern void func_8004BE50();
extern void func_8004BE84(u8 *, s32, f32);
extern void func_8004BEEC(u8 *, s32, s16);
extern void func_8004BF3C(u8 *, s32, void *);
extern void func_8004BFC4(u8 *, s32, s16);


void func_8F4001CC(void)
{
  s16 index;
  s32 species;
  f32 vec[3];
  s16 value;
  s16 cv;
  s16 maximum;
  u16 buttons;
  f32 fvalue;
  s16 *ptr;
  index = sCi.sel;
  species = sCi.species;
  ptr = &D_8F4020E8;
  if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x800)
  {
    do
    {
      (*ptr)--;
      if ((*ptr) < 0)
      {
        *ptr = 7;
      }
    }
    while (sCi.flags[sCi.sel] == 0);
  }
  if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x400)
  {
    do
    {
      (*ptr)++;
      if (1)
      {
        if ((*ptr) >= 8)
        {
          *ptr = 0;
        }
      }
    }
    while (sCi.flags[sCi.sel] == 0);
  }
  if (index != sCi.mode)
  {
    func_800226C0(1);
  }
  switch (*ptr)
  {
    case 0:
      ptr = &D_8F4020C2;
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
    {
      cv = (*ptr) - 1;
      *ptr = cv;
      if (cv <= 0)
      {
        *ptr = 1;
      }
    }
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100)
    {
      cv = (*ptr) + 1;
      *ptr = cv;
      if (cv >= 0xFE)
      {
        *ptr = 0xFD;
      }
    }
      if (species != (*ptr))
    {
      func_80042FBC(D_8F4020CC, *ptr);
      return;
    }
      break;

    case 1:
      if (D_8F4020E4 != 0)
    {
      func_8004BBA8(D_8F4020E4, D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
      {
        vec[0] -= 1.0f;
      }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
      {
        vec[0] += 1.0f;
      }
      func_8004BF3C(D_8F4020E4, D_8F4020C2, vec);
      return;
    }
      func_8004B7E0(D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
    {
      vec[0] -= 1.0f;
    }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
    {
      vec[0] += 1.0f;
    }
      func_8004BCBC(D_8F4020C2, vec);
      return;

    case 2:
      if (D_8F4020E4 != 0)
    {
      func_8004BBA8(D_8F4020E4, D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
      {
        vec[1] -= 1.0f;
      }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
      {
        vec[1] += 1.0f;
      }
      func_8004BF3C(D_8F4020E4, D_8F4020C2, vec);
      return;
    }
      func_8004B7E0(D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
    {
      vec[1] -= 1.0f;
    }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
    {
      vec[1] += 1.0f;
    }
      func_8004BCBC(D_8F4020C2, vec);
      return;

    case 3:
      if (D_8F4020E4 != 0)
    {
      func_8004BBA8(D_8F4020E4, D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
      {
        vec[2] -= 1.0f;
      }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
      {
        vec[2] += 1.0f;
      }
      func_8004BF3C(D_8F4020E4, D_8F4020C2, vec);
      return;
    }
      if ((!D_8F4020E8) && (!D_8F4020E8))
    {
    }
      func_8004B7E0(D_8F4020C2, vec);
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x200)
    {
      vec[2] -= 1.0f;
    }
      if ((*((u16 *) (((u8 *) D_80087200) + 6))) & 0x100)
    {
      vec[2] += 1.0f;
    }
      func_8004BCBC(D_8F4020C2, vec);
      return;

    case 4:
      if (D_8F4020E4 != 0)
    {
      value = func_8004BB58(D_8F4020E4, D_8F4020C2);
      ;
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
      {
        value -= 0x40;
      }
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100)
      {
        value += 0x40;
      }
      func_8004BEEC(D_8F4020E4, D_8F4020C2, value);
      return;
    }
      break;

    case 5:
      if (D_8F4020E4 != 0)
    {
      fvalue = func_8004BAE8(D_8F4020E4, D_8F4020C2);
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
      {
        fvalue -= 1.0f;
      }
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100)
      {
        fvalue += 1.0f;
      }
      func_8004BE84(D_8F4020E4, D_8F4020C2, fvalue);
      return;
    }
      fvalue = func_8004B888(D_8F4020C2);
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
    {
      fvalue = fvalue - 1.0f;
    }
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100)
    {
      fvalue += 1.0f;
    }
      func_8004BD28(D_8F4020C2, fvalue);
      return;

    case 6:
      if (D_8F4020E4 != 0)
    {
      value = func_8004BC6C(D_8F4020E4, D_8F4020C2);
      maximum = ((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_040.unk_04->unk_0A;
      ;
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
      {
        if (value > 0)
        {
          value -= 1;
        }
      }
      if (((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100) && (value < (maximum - 1)))
      {
        value += 1;
      }
      func_8004BFC4(D_8F4020E4, D_8F4020C2, value);
      return;
    }
      value = func_8004BA34(D_8F4020C2);
      maximum = ((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_040.unk_04->unk_0A;
      if ((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x200)
    {
      if (value > 0)
      {
        value -= 1;
      }
    }
      if (((*((u16 *) (((u8 *) D_80087200) + 0xC))) & 0x100) && (value < (maximum - 1)))
    {
      value += 1;
    }
      func_8004BD78(D_8F4020C2, value);
      return;

    case 7:
      if ((*((u16 *) (((u8 *) D_80087200) + 8))) & 0x8000)
    {
      if (D_8F4020E4 != 0)
      {
        func_8F400198();
        return;
      }
      /* Retail keeps the tested value in a0 across the beqz and reuses it as the
         outgoing argument here, so the call carries D_8F4020E4 even though
         func_8004BE50 (src/4C2E0.c) ignores arguments. */
      func_8004BE50(D_8F4020E4);
    }
      break;

  }

}

// PORT: func_800071A4 is declared in port_types.h

// Sets up the pair values from the mode at 0x3C, then creates the render list and
// its image and marks the list when that mode is 1.
void func_8F4009A4(void) {
    sCi.state = 0;
    if (sCi.mode2 == 2) {
        sCi.index = 0xEB;
        sCi.total = 9;
    } else {
        sCi.index = 1;
        sCi.total = 0x117;
    }
    sCi.counter = -1;
    sCi.timer = 0;
    sCi.iconList = func_800437B4(sCi.loadContext, 1, 0xA0, 0xA0);
    sCi.image = func_800071A4(0, 2, 0x28, 0x28, 0);
    func_80043B8C(sCi.iconList, 0, 0x7BDE);
    if (sCi.mode2 == 1) {
        sCi.iconList->flags |= 0x100;
    }
}

u16 func_8F400A8C(u16* image, u16 stride) {
    u32 alpha = 0;
    u32 blue = 0;
    u32 green = 0;
    u32 red = 0;
    s32 row;
    s32 col;
    s32 pitch = stride;

    /* Keep the masks on the loads: a pixel temporary changes IDO allocation. */
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            red += *image & 0xF800;
            green += *image & 0x7C0;
            blue += *image & 0x3E;
            alpha += *image & 1;
            image++;
        }
        image += pitch - 4;
    }
    red = (red >> 4) & 0xF800;
    green = (green >> 4) & 0x7C0;
    blue = (blue >> 4) & 0x3E;
    alpha = alpha >= 5; /* At least five covered texels out of sixteen. */
    return red | green | blue | alpha;
}

void func_8F400B88(u16* dest, u16* image) {
    u16 x;
    u16 y;
    u16* workingImage = image;
    u16* workingDest = dest;

    /* Sample each 4x4 block of the 160x160 source into a 40x40 thumbnail. */
    for (y = 0; y < 40; y++) {
        for (x = 0; x < 40; x++) {
            *workingDest++ = func_8F400A8C(workingImage, 160);
            workingImage += 4;
        }
        workingImage += 480; /* Remaining three source rows. */
    }
}

void func_8F400C08(s32 arg0, u8 *arg1) {
    s32 temp_a1;

    // PORT: arg1 is the host pointer of the thumbnail buffer (it was an s32 and lost its high half).
    temp_a1 = func_800356CC(4) + (arg0 * 0xC80);
    Dma_CopyChunks(arg1, (u8 *)(uintptr_t)temp_a1, (u8 *)(uintptr_t)(temp_a1 + 0xC80));
}

/* mkdraft:func_8F400C58 begin */
extern u8 *func_8004410C(); // PORT: returns the icon image (44300.c)
extern s32 func_80044144();
extern void func_80044250(s8 value);


void func_8F400C58(void) {
    switch (sCi.state) {
    case 0:
        func_80043A0C(sCi.iconList, 0, sCi.index);
        if (sCi.mode2 == 2) {
            func_80044250(sCi.counter + 1);
        }
        sCi.state = 1;
        sCi.timer = 0;
        break;
    case 1:
        if (func_80044144(sCi.iconList) != 0) {
            sCi.timer += 1;
            if (sCi.timer >= 2) {
                sCi.state = 2;
                sCi.timer = 0;
            }
        }
        break;
    case 2:
        sCi.counter += 1;
        func_8F400B88(*(u16 **)(sCi.image + 8), (u16 *)func_8004410C(sCi.iconList, 0));
        func_8F400C08(sCi.counter, *(u8 **)(sCi.image + 8));
        if (sCi.counter < (sCi.total - 1)) {
            sCi.state = 0;
            if (sCi.mode2 != 2) {
                sCi.index += 1;
            }
        } else {
            sCi.state = 3;
        }
        break;
    }
}
/* mkdraft:func_8F400C58 end */

extern u8 *func_8004BA70(s32);
extern void PokeIcon_InitResourceArchives(void);



void func_8F400DE8(void) {
    _bzero(&sCi, sizeof(sCi));
    sCi.species = 0x98;
    sCi.countdown = -1;
    sCi.loadContext = PokeIcon_AllocLoadContext(5);
    sCi.data0 = func_8004BA70(0);
    sCi.data1 = func_8004BA70(1);
    PokeIcon_InitResourceArchives();
}

void func_8F400E74(s32 arg0, s32 arg1, s32 arg2) {
    if (arg0 == arg1) {
        func_8004972C(0xFF, 0xFF, 0, 0xFF);
        return;
    }
    if (arg2 == 0) {
        func_8004972C(0x80, 0x80, 0x80, 0xFF);
        return;
    }
    func_8004972C(0xFF, 0xFF, 0xFF, 0xFF);
}

// Text overlay drawn by func_8F401918 after the preview. Always prints message 8 of
// group 66. arg0 (draw mode 2) adds the entry named by D_8F402030 for the current
// state, and arg1 (draw mode 3) adds the species number and name in D_8F402100. While a
// model is loaded (D_8F4020CC), it lists eight rows, labels 23-31, with their current
// values. func_8F400E74 brightens the row selected by D_8F4020E8 before each pair.
void func_8F400EE0(s32 arg0, s32 arg1) {
    func_800498C4();
    Font_EnableTwoCycleTexturing();
    func_8004972C(0, 0, 0xFF, 0xFF);
    func_800497E4(0xFF, 0xFF, 0xFF, 0xFF);
    func_800496A4(16, 0);
    func_800495F8(320, 40, 1, func_8004C874(66, 8));
    if (arg0 != 0) {
        func_8004972C(0, 0, 0xFF, 0xFF);
        func_800497E4(0, 0xFF, 0xFF, 0xFF);
        func_800496A4(8, 0);
        func_800495F8(320, 64, 1, func_8004C874(66, D_8F402030[sCi.mode]));
    }
    if (arg1 != 0) {
        func_8004972C(0, 0, 0xFF, 0xFF);
        func_800497E4(0, 0xFF, 0xFF, 0xFF);
        func_800496A4(8, 0);
        func_800495F8(320, 64, 1, "%03d:%s", D_8F402100, func_8004B7A4(D_8F402100));
    }
    Font_DisableTwoCycleTexturing();
    if (D_8F4020CC != NULL) {
        func_800496A4(8, 0);
        func_8F400E74(D_8F4020E8, 0, D_8F4020EC);
        func_800495F8(400, 100, 2, func_8004C874(66, 23));
        func_800495F8(400, 120, 2, func_8004C874(66, 24));
        func_8F400E74(D_8F4020E8, 1, D_8F4020EE);
        func_800495F8(400, 140, 2, func_8004C874(66, 25));
        func_8F400E74(D_8F4020E8, 2, D_8F4020F0);
        func_800495F8(400, 160, 2, func_8004C874(66, 26));
        func_8F400E74(D_8F4020E8, 3, D_8F4020F2);
        func_800495F8(400, 180, 2, func_8004C874(66, 27));
        func_8F400E74(D_8F4020E8, 4, D_8F4020F4);
        func_800495F8(400, 200, 2, func_8004C874(66, 28));
        func_8F400E74(D_8F4020E8, 5, D_8F4020F6);
        func_800495F8(400, 220, 2, func_8004C874(66, 29));
        func_8F400E74(D_8F4020E8, 6, D_8F4020F8);
        func_800495F8(400, 240, 2, func_8004C874(66, 30));
        func_8F400E74(D_8F4020E8, 7, D_8F4020FA);
        func_800495F8(400, 260, 1, func_8004C874(66, 31));
        func_8F400E74(D_8F4020E8, 0, D_8F4020EC);
        func_800495F8(400, 100, 0, "%03d", D_8F4020C2);
        func_800495F8(400, 120, 0, "%s", func_8004B7A4(D_8F4020C2));
        func_8F400E74(D_8F4020E8, 1, D_8F4020EE);
        func_800495F8(400, 140, 0, "%4d", (s32)((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_024.x);
        func_8F400E74(D_8F4020E8, 2, D_8F4020F0);
        func_800495F8(400, 160, 0, "%4d", (s32)((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_024.y);
        func_8F400E74(D_8F4020E8, 3, D_8F4020F2);
        func_800495F8(400, 180, 0, "%4d", (s32)((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_024.z);
        func_8F400E74(D_8F4020E8, 4, D_8F4020F4);
        func_800495F8(400, 200, 0, "%04X", ((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_01E.y);
        func_8F400E74(D_8F4020E8, 5, D_8F4020F6);
        func_800495F8(400, 220, 0, "%5.2f", sCi.preview->scale);
        func_8F400E74(D_8F4020E8, 6, D_8F4020F8);
        func_800495F8(400, 240, 0, "%3d", ((S1_unk_D_86002F58_004_000 *)sCi.preview->model)->unk_040.unk_08 >> 16);
    }
    func_800499EC();
}

void func_8F401464(void) {
    s32 i;
    s32 y;
    s16 *selection; // FAKE: reads D_8F4020C0 through a local pointer; diff score 655 without it.
    s16 *extra; // FAKE: reads D_8F4020FC through a local pointer; diff score 940 without it.

    Ui_DrawGradientPanel(120, 120, 400, 180, D_8F402040, D_8F402044);
    func_800498C4();
    func_800496A4(8, 0);
    Font_EnableTwoCycleTexturing();
    func_8004972C(0xFF, 0xFF, 0xFF, 0xFF);
    func_800497E4(0, 0xFF, 0xFF, 0xFF);
    func_800495BC(140, 140, func_8004C874(66, 19));
    Font_DisableTwoCycleTexturing();
    func_8004972C(0xFF, 0xFF, 0xFF, 0xFF);
    selection = &sCi.mode;
    extra = &D_8F4020FC;
    for (i = 0, y = 180; i < 5; i++, y += 22) {
        if (i != *selection) {
            func_8004972C(0xFF, 0xFF, 0xFF, 0xFF);
        } else {
            func_8004972C(0xFF, 0xFF, 0, 0xFF);
        }
        func_800495BC(140, y, func_8004C874(66, D_8F402030[i]));
        if (i == 4) {
            func_800495F8(500, y, 2, func_8004C874(66, *extra + 34));
        }
    }
    func_800499EC();
}

// Close to fragment20's func_82609938; also skips drawing when arg5 is not positive.
//@src/fragments/20/fragment20_12C460.c
// PORT: func_80046204 is declared in 44E70.h
void func_8F4015FC(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    s32 temp_v0;
    s32 var_s0;
    s32 var_s1;

    if (arg5 > 0) {
        for (var_s1 = 0; var_s1 < arg4; var_s1 += arg5) {
            temp_v0 = arg4 - var_s1;
            if (temp_v0 < arg5) var_s0 = temp_v0;
            else var_s0 = arg5;
            func_80046204((arg3 * var_s1 * 2) + arg2, 0, 2, arg3, var_s0, 0, 0, arg3, var_s0 - 1, 0, 2, 2, 0, 0, 0, 0);
            GfxRect_DrawTextured((s16)arg0, (s16)(arg1 + var_s1), (s16)arg3, (s16)var_s0, 0, 0, 0x400, 0x400, 0);
        }
    }
}

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c
extern void func_8F4001CC(void);

extern void func_8F4015FC(s32, s32, s32, s32, s32, s32);
#define GFX_DL D_800D0510
void func_8F401750(void) {
    s16 temp_a3;
    u8 *temp_t2;
    s32 temp_a2;
    s32 temp_t3;
    s32 temp_t7;

    temp_t2 = (u8 *)sCi.preview;
    temp_a2 = (intptr_t)sCi.pixels;
    if ((temp_t2 != NULL) && (temp_a2 != 0)) {
        temp_a3 = sCi.preview->width;
        temp_t3 = sCi.preview->height;
        temp_t7 = (0x800 / temp_a3) & ~1;
        gSPDisplayList(GFX_DL++, D_80094E38);
        gDPSetRenderMode(GFX_DL++, 0x0F0A4000, 0);
        func_8F4015FC(0x64, 0x64, temp_a2, temp_a3, temp_t3, temp_t7);
    }
}

/* mkdraft:func_8F401828 begin */
#define GFX_DL D_800D0510

// Draw the 40x40 preview thumbnail of grid cell D_8F402102: column (*index % 16) and
// row ((*index / 16) % 10), offset from D_8F402048/D_8F40204C.


void func_8F401828(void) {
    s32 handle;
    s16 *index;
    s32 x;
    s32 y;

    handle = D_8F4020D0;
    // FAKE: the cell index is read through an address local because that is the only
    // spelling found that makes uopt keep it in t6 for the whole body; direct reads of
    // D_8F402102 put it in t0 and move every later temporary register down one;
    // diff score 535 without it.
    index = &D_8F402102;
    if ((handle != 0) && (*index >= 0)) {
        x = *index % 16;
        y = (*index / 16) % 10;
        gSPDisplayList(GFX_DL++, D_80094E38);
        Gfx_DrawTextureRgba16((x * 40) + D_8F402048, (y * 40) + D_8F40204C, 40, 40,
                              *(u8 **)(sCi.image + 8), 40, 0);
    }
}
/* mkdraft:func_8F401828 end */

extern void BgStage_DrawFrame(void);
extern void func_8F400EE0(s32, s32);

// Per-frame draw callback; arg0 1/2/3 selects the mode-specific setup.
// D_8F4020C0 is an unnamed struct: a pointer at +0x10 and an s16 countdown at +4.
void func_8F401918(s32 arg0) {
    s32 sp1C;
    s32 sp18;

    sp1C = 0;
    sp18 = 0;
    if (sCi.iconList != NULL) {
        func_80043E70(sCi.iconList, 1);
    }
    BgStage_DrawFrame();
    if (sCi.countdown != 0) {
        GfxImage_FillCurrent(&D_800D0510, 0x7BDF);
        if (sCi.countdown > 0) {
            sCi.countdown -= 1;
        }
    }
    if (arg0 == 1) {
        func_8F401464();
    }
    func_8F401750();
    func_8F401828();
    switch (arg0) {
        case 2:
            sp1C = 1;
            break;
        case 3:
            sp18 = 1;
            break;
    }
    func_8F400EE0(sp1C, sp18);
    func_80008648();
}


s32 func_8F401A08(void) {
    s16 *arg0 = &sCi.mode;
    s32 sp1C;
    s32 previous;

    sp1C = 0;
    previous = *arg0;
    if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x800) {
        (*arg0)--;
        if (*arg0 < 0) {
            *arg0 = 4;
        }
    }
    if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x400) {
        (*arg0)++;
        if (*arg0 >= 5) {
            *arg0 = 0;
        }
    }
    if (previous != *arg0) {
        func_800226C0(1);
    }
    if (*arg0 == 4) {
        if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x200) {
            sCi.mode2 -= 1;
            if (sCi.mode2 < 0) {
                sCi.mode2 = 0;
            }
        }
        if (*(u16 *)((u8 *)D_80087200 + 0xC) & 0x100) {
            sCi.mode2 += 1;
            if (sCi.mode2 >= 3) {
                sCi.mode2 = 2;
            }
        }
    }
    if (*(u16 *)((u8 *)D_80087200 + 8) & 0x8000) {
        sp1C = 1;
        func_800226C0(2);
    } else if (*(u16 *)((u8 *)D_80087200 + 8) & 0x4000) {
        sp1C = -1;
        func_800226C0(3);
    }
    return sp1C;
}
extern void func_8F4001CC();

s32 func_8F401B74(s32 arg0) {
    s32 sp1C;

    sp1C = 0;
    func_8F4001CC();
    if ((*(u16 *)((u8 *)(D_80087200) + (8))) & 0x4000) {
        sp1C = -1;
        func_800226C0(3);
    }
    return sp1C;
}

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c
extern void func_8F4001CC(void);

s32 func_8F401BC4(s32 arg0) {
    s32 sp1C;
    s32 sp18;

    sp18 = 0;
    func_8F400C58();
    if (((*(u16 *)((u8 *)(D_80087200) + 8)) & 0x4000) &&
        (D_8F402102 >= (D_8F402104 - 1))) {
        sp18 = -1;
        func_800226C0(3);
    }
    return sp18;
}

/* mkdraft:func_8F401C30 begin */
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: main_pool_push_state is declared in main_pool.h

s32 func_8F401C30(s32 arg0) {
    s32 var_s0 = arg0;
    s32 temp_v0;

    switch (var_s0) {
        case 0:
            if (StageContext_GetFadeMode() == 0) {
                var_s0 = 1;
            }
            break;
        case 1:
            temp_v0 = func_8F401A08();
            if (temp_v0 != 0) {
                if (temp_v0 > 0) {
                    main_pool_push_state(D_8F40203C);
                    if (sCi.mode != 4) {
                        var_s0 = 2;
                        func_8F400020();
                    } else {
                        var_s0 = 3;
                        D_8F4020C4 = 2;
                        func_8F4009A4();
                    }
                } else {
                    var_s0 = 4;
                    StageFade_StartFromTransparent(5);
                }
            }
            break;
        case 2:
            if (func_8F401B74(0)) {
                var_s0 = 1;
                main_pool_pop_state(D_8F40203C);
                sCi.preview = NULL;
                D_8F4020D8 = 0;
            }
            break;
        case 3:
            if (func_8F401BC4(0)) {
                var_s0 = 1;
                main_pool_pop_state(D_8F40203C);
                sCi.iconList = NULL;
                sCi.image = NULL;
                D_8F4020C4 = -1;
            }
            break;
        case 4:
            if (StageContext_GetFadeMode() == 1) {
                var_s0 = 5;
            }
            break;
    }
    return var_s0;
}
/* mkdraft:func_8F401C30 end */

/* mkdraft:func_8F401D88 begin */
extern s32 func_8004B7E0(s32, void *);
extern f32 func_8004B888(s32);
extern s32 func_8004BA34(s32);
extern f32 func_8004BAE8(u8 *, s32);
extern s16 func_8004BB58(u8 *, s32);
extern s32 func_8004BBA8(u8 *, s32, void *);
extern s32 func_8004BC6C(u8 *, s32);
extern void func_80064D28(void);


void func_8F401D88(void) {
    s32 var_s0;

    var_s0 = 0;
    func_800086A4(2);
    StageFade_StartFromOpaque(5);
    do {
        func_80064D28();
        if (sCi.preview != NULL) {
            ModelPreviewState *preview = sCi.preview;
            S1_unk_D_86002F58_004_000 *model = (S1_unk_D_86002F58_004_000 *)preview->model;

            if (func_80043064((u8 *)preview) != 0) {
                model->unk_01E.x = 0;
            }
            if (sCi.cur != NULL) {
                preview->scale = func_8004BAE8(sCi.cur, sCi.species);
                model->unk_01E.y = func_8004BB58(sCi.cur, sCi.species);
                func_8004BBA8(sCi.cur, sCi.species, &model->unk_024);
                ModelAnim_SetFrame((u8 *)model, (s16)func_8004BC6C(sCi.cur, sCi.species));
            } else {
                preview->scale = func_8004B888(sCi.species);
                func_8004B7E0(sCi.species, &model->unk_024);
                if (sCi.flags[6] != 0) {
                    ModelAnim_SetFrame((u8 *)model, (s16)func_8004BA34(sCi.species));
                }
            }
            sCi.pixels = func_80043678((u8 *)preview);
        }
        func_8F401918(var_s0);
        var_s0 = func_8F401C30(var_s0);
    } while (var_s0 != 5);
}
/* mkdraft:func_8F401D88 end */

extern void Dma_CopyChunks(u8 *arg0, u8 *arg1, u8 *arg2);// PORT: as defined in game/src/4420.c
extern void func_8F4001CC(void);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
// PORT: StageContext_Allocate is declared in port_types.h
// PORT: func_8004C09C is declared in port_types.h

extern void func_8004C4B0(s32);
extern void Asset_LoadToSegment(s32, u8 *, u8 *, s32);
// PORT: func_80008514 is declared in port_types.h
extern void func_80047610(void);
extern void func_8004C398(void);
extern u8 D_1000000[];
extern u8 D_446E30[];
extern u8 D_447D00[];
s32 fragment72_main(s32 arg0, s32 arg1) {
    void *sp24; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x49434D4B);
    Gfx_InitDisplayListBuffers(0x18000, 0);
    sp24 = StageContext_Allocate(1, 0, 2, 0, 2, 1);
    func_8004C09C(3);
    func_8004C4B0(0x42);
    func_80047588(0x18, 0);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol at 0x01000000) */, &D_446E30, &D_447D00, 0);
    func_8F400DE8();
    func_80008514(sp24);
    func_8F401D88();
    func_80008574();
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x49434D4B);
    return 0;
}
