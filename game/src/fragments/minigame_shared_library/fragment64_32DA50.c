#include "global.h"
#include "fragment64.h"
#include "7A50.h"
#include "3280.h"
#include "3A00.h"

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_AllocAligned is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: func_87F024F4 is declared in port_types.h
void func_87F0ADE0(MinigameRenderPool *arg0, u32 count) {
    MinigameModelSlot *nodes;
    MinigameRenderData *extra;
    void *pool;
    u32 i;

    pool = MainPool_AllocState(main_pool_get_available(), 0);
    nodes = MainPool_AllocAligned(pool, count * sizeof(MinigameModelSlot), 4); // PORT: host sizes (were 396 and 16)
    extra = MainPool_AllocAligned(pool, count * sizeof(MinigameRenderData), 4);
    MainPool_FinalizeAllocation(pool);
    arg0->data = extra;
    func_87F024F4(&arg0->pool, nodes, count);
    for (i = 0; i < count; i++) {
        nodes[i].model.unk_000.unk_14 = (intptr_t)&extra[i]; // (N64 slot offset 0x38)
        extra[i].displayList = NULL;
        extra[i].image = NULL;
        extra[i].draw = NULL;
        extra[i].data = NULL;
    }
}

// PORT: func_87F025B8 is declared in port_types.h
// PORT: GfxImage_Allocate is declared in port_types.h
// Takes a slot of the pool and gives it a width x height RGBA16 picture and the quad that shows it.
MinigameModelSlot *func_87F0AEC0(MinigameRenderPool *arg0, void (*update)(void), s32 segment, s32 width, s32 height,
                                 void (*draw)(MinigameRenderData *), void *data) {
    MinigameModelSlot *entry;
    MinigameRenderData *state;

    entry = func_87F025B8(&arg0->pool, update);
    if (entry != NULL) {
        state = (MinigameRenderData *)entry->model.unk_000.unk_14;
        state->displayList = func_87F08E7C(width, height, 0, 2, segment);
        state->image = GfxImage_Allocate(0, 2, width, height, 0);
        state->draw = draw;
        state->data = data;
    }
    return entry;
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

void GfxImage_SetRenderTarget(Gfx **displayList, GfxImage *image);              /* extern */ // PORT: as defined in game/src/7A50.c
M2C_UNK BgStage_DrawFrame();                            /* extern */

// Draws every in-use slot's picture: the colour image becomes the picture, then the slot's draw callback runs.
void func_87F0AF4C(MinigameRenderPool *arg0) {
    MinigameModelSlot *slot;
    MinigameRenderData *state;

    for (slot = arg0->pool.head; slot != NULL; slot = slot->next) {
        state = (MinigameRenderData *)slot->model.unk_000.unk_14;
        GfxImage_SetRenderTarget(&D_800D0510, state->image);
        if (state->draw != NULL) {
            state->draw(state);
        }
    }
    BgStage_DrawFrame();
}
