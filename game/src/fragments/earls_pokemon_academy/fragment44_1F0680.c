#include "global.h"
#include "fragment44.h"
#include "44E70.h"
#include "47580.h"
#include "7A50.h"
#include "3280.h"
#include "4C2E0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: main_pool_alloc is declared in main_pool.h




extern u8 *Icon_LoadForPokemon(u8 *, s32, u8 *);
extern s32 Ui_DrawGradientQuad(s32, s32, s32, s32, void *, void *);
extern void Icon_Draw(s32, s32, u8 *, s32, s32);
extern void *Species_GetName(s32 arg0);// PORT: as defined in game/src/4C2E0.c
void Fragment44_RenderScrollRecord(u8 *buffer, F44GridCell *record, s16 code, s16 index, s16 x, s16 y) {
    Gfx *cursor;
    GfxImage *image;
    s32 font_height;
    record->active = 1;
    record->unk_2 = index;
    record->x = x;
    record->y = y;
    record->code = (s16)code;
    image = record->texture;
    Icon_LoadForPokemon(buffer, (s16)code, NULL);
    GfxImage_SetRenderTarget(&D_800D0510, image);
    Ui_DrawGradientQuad(0, 0, image->width, image->height, &D_8AF26450, &D_8AF26454);
    cursor = D_800D0510++;
    gSPDisplayList(cursor, D_80094E38);
    Icon_Draw((s32)image->width / 2, 4, buffer, 1, 0);
    Font_ResetDrawState();
    Font_SetActive(4, 0);
    Font_SetEnvColor(255, 255, 255, 200);
    font_height = Font_GetHeight(4);
    Font_PrintfAligned((s32)image->width / 2, image->height - font_height, 1, D_8AF28940, (char *)Species_GetName((s16)code));
    Font_EndDraw();
}

s32 func_8AF02584(u8 *arg0, F44ListObject *arg1, s16 arg2, s16 arg3, s16 arg4) {
    s32 status_flag;
    s32 status_index;
    s32 has_active_status;
    F44GridCell *status_entry;

    status_flag = (s16)arg1->body.grid.columnStep; // PORT: the N64 reads the low half of the word
    if (arg2 <= 0 || arg2 >= 252) {
        return 0;
    }
    status_entry = arg1->body.grid.cells;
    for (status_index = 0; status_index < 36; status_index++, status_entry++) {
        if (status_entry->active == 1 && status_entry->code == arg2) {
            return 0;
        }
    }
    has_active_status = 0;
    status_entry = arg1->body.grid.cells;
    for (status_index = 0; status_index < 36; status_index++, status_entry++) {
        if (status_entry->active == 0) {
            has_active_status = 1;
            break;
        }
    }
    if (has_active_status == 0) {
        return has_active_status * 0; // FAKE: keeps the flag live across the branch ($a0, plain bnez); without it, score 440
    }
    Fragment44_RenderScrollRecord(arg0, status_entry, arg2, arg3, arg1->body.grid.left + arg1->x + arg3 * status_flag, arg4);
    return 1;
}

void Fragment44_CullScrollRecordsAbove(F44ListObject *arg0) {
    s32 i;
    F44GridCell *entry;
    s16 limit;
    s16 step;

    step = (s16)arg0->body.grid.rowStep;
    entry = arg0->body.grid.cells;
    limit = arg0->body.grid.cellTop + arg0->y - step;
    for (i = 0; i < 36; i++) {
        if (entry->active == 1 && entry->y < limit) {
            entry->active = 0;
        }
        entry++;
    }
}

void Fragment44_CullScrollRecordsBelow(F44ListObject *arg0) {
    s32 i;
    F44GridCell *entry;
    s16 limit;
    s16 step;

    step = (s16)arg0->body.grid.rowStep;
    entry = arg0->body.grid.cells;
    limit = step * (arg0->body.grid.visibleRows - 1) + (arg0->body.grid.cellTop + arg0->y);
    for (i = 0; i < 36; i++) {
        if (entry->active == 1 && entry->y > limit) {
            entry->active = 0;
        }
        entry++;
    }
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: func_8AC00FFC is declared in fragment43.h
// PORT: func_8AC01064 is declared in fragment43.h

// Row-job callback. Every mode records the job's tag in D_8AF2BF30 and clears its busy byte.
// Mode 0 deactivates the job. Mode 1 loads the tag's archive, allocates rows * width 0xC80-byte
// cells and builds them with func_8AF02584, one row of `width` pixel codes at a time, stopping at
// a -1 code or a failed build. Mode 2 deactivates the job and releases the archive.
void func_8AF0282C(struct Fragment44RowJob *job, s16 mode) {
    // Defined here so the two stores share retail's `lui $at`; pinned at 0x8AF2BF30 in
    // datamig_bss.ld.
    static struct { s32 tag; u8 busy; } D_8AF2BF30;
    s32 tag;
    s32 pad[4]; // FAKE: gives the 0x70-byte frame
    void *owner;
    u16 *pixels;
    s16 width;
    s16 rows;
    s16 position;
    s16 step;
    u8 *dst;
    s32 i;
    s32 j;

    width = job->width;
    rows = job->rows;
    pixels = job->pixels;
    owner = job->owner;
    position = job->position;
    step = job->step;
    tag = job->tag;
    D_8AF2BF30.tag = tag;
    D_8AF2BF30.busy = 0;
    switch (mode) {
        case 0:
            job->active = 0;
            break;
        case 1:
            main_pool_get_available();
            func_8AC00FFC(tag);
            dst = (u8 *)main_pool_alloc(width * 0xC80 * (u32)rows, 0);
            main_pool_get_available();
            for (i = 0; i < rows; i++) {
                for (j = 0; j < width; j++) {
                    s16 px = *pixels;
                    if (px == -1) {
                        return;
                    }
                    if (func_8AF02584(dst, owner, px, j, position) == 0) {
                        return;
                    }
                    dst += 0xC80;
                    pixels++;
                }
                position += step;
            }
            break;
        case 2:
            job->active = 0;
            func_8AC01064(tag);
            break;
    }
}


void func_8AF0299C(F44ListObject *arg0) {
    s16 row;
    s16 step;
    s32 width;
    F44Grid *config;
    s16 *pixels;
    s16 position;
    config = &arg0->body.grid;
    row = (u32)config->firstRow - 1;
    step = (s16)config->rowStep;
    width = config->columns;
    position = config->firstRow - 1;
    if (position >= 0) {
        position = (config->top + arg0->y) + step * -1;
        pixels = config->items + row * width;
        D_8AF2BDE0.tag = 0x4F474954;
        D_8AF2BDE0.owner = arg0;
        D_8AF2BDE0.pixels = (u16 *)pixels;
        D_8AF2BDE0.width = width;
        D_8AF2BDE0.rows = 1;
        D_8AF2BDE0.position = position;
        D_8AF2BDE0.step = step;
        D_8AF2BDE0.active = 1;
    }
}

void Fragment44_PrepareTrailingScrollRow(F44ListObject *arg0) {
    s16 count;
    s16 row;
    s16 step;
    s16 width;
    F44Grid *config;
    s16 *pixels;
    s16 position;

    config = &arg0->body.grid;
    step = (s16)config->rowStep;
    width = (s16)config->columns;
    count = config->unk_3E + config->visibleRows;
    row = config->firstRow + count;
    if (config->lastRow >= row) {
        position = (s16)(config->top + arg0->y + step * count);
        pixels = config->items + row * width;
        D_8AF2BDF8.tag = 0x4F474942;
        D_8AF2BDF8.owner = arg0;
        D_8AF2BDF8.width = width;
        D_8AF2BDF8.rows = 1;
        D_8AF2BDF8.position = position;
        D_8AF2BDF8.step = step;
        D_8AF2BDF8.active = 1;
        D_8AF2BDF8.pixels = (u16 *)pixels;
    }
}

void func_8AF02AE0(F44ListObject *arg0, struct Fragment44RowJob *job, s32 tag) {
    F44Grid *config = &arg0->body.grid;
    s32 width = config->columns;
    s32 limit = config->count;
    s16 step = (s16)config->rowStep;
    s16 end;
    s16 rows;
    s16 row;
    s16 position;
    s16 *pixels;

    end = config->columns * config->firstRow;
    row = config->firstRow;
    rows = config->loadRows;
    if (end <= limit) {
        position = config->top + arg0->y;
        pixels = config->items + row * width;
        job->tag = tag;
        job->owner = arg0;
        job->pixels = (u16 *)pixels;
        job->width = width;
        job->rows = rows;
        job->position = position;
        job->step = step;
        job->active = 1;
    }
}

void Fragment44_ShiftActiveScrollRecords(F44ListObject *arg0, s16 delta) {
    s32 i;
    F44GridCell *entry;

    if (delta == 0) { return; }
    entry = arg0->body.grid.cells;
    i = 0;
    do {
        if (entry->active == 1) {
            entry->y += delta;
        }
        entry++;
        i++;
    } while (i < 36);
}

// PORT: GfxImage_Allocate is declared in port_types.h
void Fragment44_InitializeScrollList(F44ListObject *arg0, s16 *arg1, struct Fragment44RowJob *job, s32 tag) {
    F44Grid *config;
    F44GridCell *record;
    s16 value;
    s32 step;
    s32 stride;
    s16 visible;
    s32 last_row;
    s32 i;

    config = &arg0->body.grid;
    step = config->rowStep;
    stride = config->columns;
    visible = config->visibleRows;
    record = config->cells;
    config->mode = 0;
    config->items = arg1;
    config->count = 0;
    while (1) {
        value = *arg1;
        if (value < 0) { break; }
        config->count++;
        arg1++;
    }
    last_row = config->count / stride - 1;
    if (config->count % stride > 0) { last_row++; }
    config->lastRow = last_row;
    config->lastRow16 = last_row;
    config->maxScroll = (last_row - visible) * step;
    config->loadRows = visible + 1;
    if (config->count > 0) {
        config->cellCount = (visible + 2) * stride;
        if (config->cellCount > 36) { config->cellCount = 36; }
        i = 0;
        if (config->cellCount > 0) {
            do {
                record->active = 0;
                record->unk_2 = 0;
                record->x = 0;
                record->y = 0;
                record->code = 0;
                record->texture = GfxImage_Allocate(0, 2, 0x50, 0x3C, 0);
                record++;
                i++;
            } while (i < config->cellCount);
        }
        func_8AF02AE0(arg0, job, tag);
    }
}

void func_8AF02DA4(F44ListObject *arg0, s16 *arg1) {
    Fragment44_InitializeScrollList(arg0, arg1, &D_8AF2BE10, 0x4943414C);
}

void func_8AF02DD0(F44GridCell *arg0) {
    u8 *image;
    s32 width;
    s32 height;
    GfxImage *texture;
    s16 kind;
    s16 x;

    if (arg0->active != 1) {
        return;
    }
    texture = arg0->texture;
    kind = arg0->x;
    height = texture->height;
    width = texture->width;
    x = arg0->y;
    image = texture->img_p;
    Gfx_DrawTextureRgba16(kind, x, width, height / 3, image, width, 0x200000);
    image += width * height / 3 * 2;
    Gfx_DrawTextureRgba16(kind, x + height / 3, width, height / 3, image, width, 0x200000);
    image += width * height / 3 * 2;
    Gfx_DrawTextureRgba16(kind, x + height * 2 / 3, width, height / 3, image, width, 0x200000);
}

void func_8AF02F18(F44ListObject *arg0) {
    s32 i;
    F44GridCell *ptr;

    gSPDisplayList(D_800D0510++, D_80094E00);
    if (arg0->body.grid.cellCount > 0) {
        ptr = arg0->body.grid.cells;
        i = 0;
        do {
            func_8AF02DD0(ptr);
            i++;
            ptr++;
        } while (i < arg0->body.grid.cellCount);
    }
    gSPDisplayList(D_800D0510++, D_80094F50);
}

extern void func_8AF00130(s32);

void Fragment44_StepScrollUp(F44ListObject *arg0) {
    F44Grid *state = &arg0->body.grid;

    if (state->row > 0) {
        if (state->cursorRow > 0) {
            state->cursorRow--;
        } else {
            if (state->targetScroll < 0) {
                state->targetScroll += state->rowStep;
                if (state->targetScroll > 0) { state->targetScroll = 0; }
                state->moving = 1;
                func_8AF0299C(arg0);
            }
        }
        state->row--;
        func_8AF00130(1);
    }
}

void Fragment44_StepScrollDown(F44ListObject *arg0) {
    F44Grid *state = &arg0->body.grid;

    if (state->row >= state->lastRow16) { return; }
    if (state->cursorRow < state->visibleRows) {
        state->cursorRow++;
    } else {
        if (state->targetScroll > -state->maxScroll) {
            state->targetScroll -= state->rowStep;
            if (state->targetScroll < -state->maxScroll) { state->targetScroll = -state->maxScroll; }
            state->moving = 1;
            Fragment44_PrepareTrailingScrollRow(arg0);
        }
    }
    state->row++;
    func_8AF00130(1);
}

void Fragment44_AlignAndStepScrollUp(F44ListObject *arg0) {
    F44Grid *state = &arg0->body.grid;

    state->row = state->row - state->cursorRow;
    if (state->row < 0) { state->row = 0; }
    state->cursorRow = 0;
    if (state->row > 0) {
        if (state->targetScroll < 0) {
            state->targetScroll += state->rowStep;
            if (state->targetScroll > 0) { state->targetScroll = 0; }
            state->moving = 1;
            func_8AF0299C(arg0);
        }
        state->row--;
        func_8AF00130(0xC4);
    }
}

void Fragment44_AlignAndStepScrollDown(F44ListObject *arg0) {
    F44Grid *state = &arg0->body.grid;

    state->row = state->row + state->visibleRows - state->cursorRow;
    if (state->row > state->lastRow16) { state->row = state->lastRow16; }
    state->cursorRow = state->visibleRows;
    if (state->row >= state->lastRow16) { return; }
    if (state->targetScroll > -state->maxScroll) {
        state->targetScroll -= state->rowStep;
        if (state->targetScroll < -state->maxScroll) { state->targetScroll = -state->maxScroll; }
        state->moving = 1;
        Fragment44_PrepareTrailingScrollRow(arg0);
    }
    state->row++;
    func_8AF00130(0xC4);
}

/* mkdraft:func_8AF0326C begin */
// PORT: func_8AC007FC is declared in fragment43.h
extern void func_8AF00130(s32);



s32 func_8AF0326C(F44ListObject *arg0)
{
  s32 was_scrolling;
  was_scrolling = 0;
  switch (arg0->kind)
  {
    case 4:
      func_8AC007FC();
      if ((arg0->body.grid.moving) == 1)
    {
      s32 previous;
      if ((arg0->body.grid.targetScroll) < (arg0->body.grid.scroll))
      {
        previous = arg0->body.grid.scroll;
        arg0->body.grid.scroll = (arg0->body.grid.scroll) - (arg0->body.grid.speed);
        if ((arg0->body.grid.targetScroll) >= (arg0->body.grid.scroll))
        {
          (arg0->body.grid.firstRow)++;
          arg0->body.grid.moving = 0;
          arg0->body.grid.scroll = arg0->body.grid.targetScroll;
          was_scrolling = 1;
          Fragment44_CullScrollRecordsAbove(arg0);
        }
        Fragment44_ShiftActiveScrollRecords(arg0, (s16) ((arg0->body.grid.scroll) - previous));
      }
      else
        if ((arg0->body.grid.scroll) < (arg0->body.grid.targetScroll))
      {
        s32 previous;
        previous = arg0->body.grid.scroll;
        arg0->body.grid.scroll = (arg0->body.grid.speed) + (arg0->body.grid.scroll);
        if ((arg0->body.grid.scroll) >= (arg0->body.grid.targetScroll))
        {
          (arg0->body.grid.firstRow)--;
          arg0->body.grid.moving = 0;
          arg0->body.grid.scroll = arg0->body.grid.targetScroll;
          was_scrolling = 1;
          Fragment44_CullScrollRecordsBelow(arg0);
        }
        Fragment44_ShiftActiveScrollRecords(arg0, (s16) ((arg0->body.grid.scroll) - previous));
      }
    }
      if ((arg0->body.grid.moving) == 0)
    {
      if ((arg0->body.grid.mode) == 0)
      {
        if (((struct ScrollInput *) D_8AF263C0)->repeat & 0x800)
        {
          Fragment44_StepScrollUp(arg0);
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->repeat & 0x400)
        {
          Fragment44_StepScrollDown(arg0);
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->repeat & 0x200)
        {
          if ((arg0->body.grid.column) > 0)
          {
            func_8AF00130(1);
            (arg0->body.grid.column)--;
          }
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->repeat & 0x100)
        {
          if ((arg0->body.grid.column) < ((arg0->body.grid.columns) - 1))
          {
            func_8AF00130(1);
            (arg0->body.grid.column)++;
          }
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x800)
        {
          if (was_scrolling == 1)
          {
            Fragment44_StepScrollUp(arg0);
            return -1;
          }
          break;
        }
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x400)
        {
          if (was_scrolling == 1)
          {
            Fragment44_StepScrollDown(arg0);
            return -1;
          }
          break;
        }
        if ((!(((struct ScrollInput *) D_8AF263C0)->held & 0x200)) && (((struct ScrollInput *) D_8AF263C0)->held & 0x100))
        {
          // FAKE: empty guard left in the retail build; it only consumes the
          // held-mask result and has no body.
        }
        break;
      }
      if ((arg0->body.grid.mode) == 1)
      {
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x800)
        {
          Fragment44_AlignAndStepScrollUp(arg0);
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x400)
        {
          Fragment44_AlignAndStepScrollDown(arg0);
          return -1;
        }
        break;
      }
      if ((arg0->body.grid.mode) == 2)
      {
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x8)
        {
          Fragment44_AlignAndStepScrollUp(arg0);
          return -1;
        }
        if (((struct ScrollInput *) D_8AF263C0)->held & 0x4)
        {
          Fragment44_AlignAndStepScrollDown(arg0);
          return -1;
        }
        break;
      }
      break;
    }
      break;

    case 6:
      break;

  }

  return 0;
}
/* mkdraft:func_8AF0326C end */
