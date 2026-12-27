#include "global.h"
#include "fragment64_shared.h"
#include "fragment64.h"
#include "4CC20.h"
#include "38A00.h"
#include "3A00.h"
#include "40600.h"
#include "3280.h"
#include "fragment64.h"

void fragment64_main(s32 value) {
    D_87F11768->framesPerCount = value;
}

// PORT: main_pool_get_available is declared in main_pool.h
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
// PORT: ResourceManager_GetTexture is declared in port_types.h
extern Gfx *func_87F08E3C(void *, s32);
extern void *GeoNode_CreateContainer(void *, void *);
// PORT: func_87F0252C is declared in port_types.h

void func_87F00030(void) {
    u8 *var_v0;

    D_87F11768 = &D_87F11770;
    D_87F11768->framesPerCount = 20;
    D_87F11768->timer = D_87F11768->framesPerCount * 5;
    D_87F11768->flags = 0;
    D_87F11768->state = 0;
    var_v0 = MainPool_AllocState(main_pool_get_available(), 0);
    D_87F11768->geo = process_geo_layout(var_v0, D_87F0F5B8);
    MainPool_FinalizeAllocation(var_v0);
    ResourceManager_LoadTextureFile(360);
    D_87F11768->countDL = func_87F08E3C((void *)ResourceManager_GetTexture(360, 0), 0x0F000000);
    D_87F11768->finalDL = func_87F08E3C((void *)ResourceManager_GetTexture(360, 3), 0x0F000000);
    GeoNode_CreateContainer(NULL, D_87F11750);
    func_87F0252C(D_87F11750, &D_87F11768->pool, D_87F11768->slots, 1);
}

// PORT: func_87F026E8 is declared in port_types.h

void func_87F00138(void) {
    f32 temp_fa0;
    f32 sp18;
    f32 temp_fa0_2;
    f32 temp_fa1;
    f32 temp_ft5;
    f32 temp_fv0;
    f32 temp_fv0_2;
    f32 temp_fv0_3;
    f32 temp_fv1;
    f32 var_fv0;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;

    if (((MinigameModelSlot *)D_87F119DC)->flags & 0x10000000) {
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = (f32)(D_87F11438 * ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x + ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x);
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = (f32)(((MinigameModelSlot *)D_87F119DC)->model.unk_030.y + D_87F1143C);
        if (((MinigameModelSlot *)D_87F119DC)->model.unk_030.x < D_87F11440) {
            func_87F026E8(&D_87F11768->pool, D_87F11768->slots);
        }
    } else {
        var_fv0 = (1.0f - D_87F11768->fraction) * 560.0f;
        if (var_fv0 > 90.0f) {
            var_fv0 = 90.0f;
        }
        temp_fv1 = var_fv0 * D_87F11444;
        // FAKE: scores 60 when these statements are spread over separate lines.
        // IDO 7.1 orders the table base load (lui/addiu) against the index shift
        // (sra) differently depending on which source line the statements share;
        // one shared line is the layout that puts sra first, as the target does.
        // The rounding and the sine-table read are one step of the same angle.
        { if (temp_fv1 >= 0.0f) { var_v0 = (s32)(temp_fv1 + 0.5f); } else { var_v0 = (s32)(temp_fv1 - 0.5f); } temp_ft5 = D_80087E50[((s32)(var_v0 & 0xFFFF)) >> 4]; }
        temp_fa0 = (1.0f - D_87F11768->fraction) * 1080.0f;
        temp_fv0_2 = (1.0f - D_87F11768->fraction) * 90.0f * D_87F11448;
        if (temp_fv0_2 >= 0.0f) {
            var_v0_2 = (s32)(temp_fv0_2 + 0.5f);
        } else {
            var_v0_2 = (s32)(temp_fv0_2 - 0.5f);
        }
        sp18 = 1.0f - D_80087E50[((s32)(var_v0_2 & 0xFFFF)) >> 4];
        temp_fa0_2 = temp_fa0 * D_87F1144C;
        if (temp_fa0_2 >= 0.0f) {
            var_v0_3 = (s32)(temp_fa0_2 + 0.5f);
        } else {
            var_v0_3 = (s32)(temp_fa0_2 - 0.5f);
        }
        temp_fa1 = temp_ft5 * D_87F11450;
        temp_fv0_3 = 2.0f * ((D_80087E50[((s32)(var_v0_3 & 0xFFFF)) >> 4] * temp_fa1 * sp18) + temp_ft5);
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = temp_fv0_3;
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.x = temp_fv0_3;
        if (temp_fa0_2 >= 0.0f) {
            var_v0_3 = (s32)(temp_fa0_2 + 0.5f);
        } else {
            var_v0_3 = (s32)(temp_fa0_2 - 0.5f);
        }
        ((MinigameModelSlot *)D_87F119DC)->model.unk_030.y = (f32)(2.0f * ((D_80088E50[((s32)(var_v0_3 & 0xFFFF)) >> 4] * temp_fa1 * sp18) + temp_ft5));
    }
}

/* mkdraft:func_87F003F8 begin */
extern void GeoRender_ApplyMaterialState(void);

void func_87F003F8(s32 arg0, s32 arg1) {
    MinigameCountdown *state;
    void *handle; // PORT: a pointer (was 32-bit)
    Gfx *display_list;

    if (arg0 == 5) {
        state = D_87F11768;
        if (state->count < 4) {
            if (state->count == 0) {
                display_list = state->finalDL;
            } else {
                display_list = state->countDL;
            }
            handle = ResourceManager_GetTexture(360, D_87F0F5EC[state->count]);
            gDPPipeSync(D_800D0510++);
            gDPSetPrimColor(D_800D0510++, 0, 0, 255, 150, 240, 255);
            gDPSetEnvColor(D_800D0510++, 30, 0, 25, 255);
            gDPSetCombine(D_800D0510++, 0x30FFFF, 0x5FFEF238);
            gSPSegment(D_800D0510++, 15, Texture_GetData((u8 *)handle));
            gSPDisplayList(D_800D0510++, display_list);
            GeoRender_ApplyMaterialState();
        }
    }
}
/* mkdraft:func_87F003F8 end */

// PORT: func_87F026E8 is declared in port_types.h
// PORT: func_87F025B8 is declared in port_types.h
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *, s16, s16, void *);
extern void GeoNode_SetCallback(void *, void *, void *); // PORT: called undeclared by the decomp (IDO declares it implicitly)
void func_87F00534(f32 arg0, f32 arg1) {
    MinigameModelSlot *obj; // PORT: typed (was u8 *; the N64 offsets 0x24.. are the model's)

    func_87F026E8(&D_87F11768->pool, D_87F11768->slots);
    obj = func_87F025B8(&D_87F11768->pool, func_87F00138);
    if (obj != NULL) {
        GeoNode_SetCallback(&obj->model, NULL, obj);
        ModelRenderer_ClearDisplayObject(&obj->model);
        Model_InitDisplayObject((u8 *)&obj->model, 0, -1, D_87F11768->geo);
        obj->model.unk_024.x = arg0;
        obj->model.unk_024.y = arg1;
        obj->model.unk_030.x = 0.0f;
        obj->model.unk_030.y = 0.0f;
        obj->model.unk_030.z = 1.0f;
    }
}

void func_87F005F0(f32 arg0, f32 arg1) {
    D_87F11768->timer = D_87F11768->framesPerCount * 5;
    D_87F11768->flags = 2;
    D_87F11768->state = 0;
    D_87F11768->count = D_87F11768->timer / D_87F11768->framesPerCount;
    D_87F11768->fraction = 0.0f;
    func_87F00534(arg0, arg1);
}

void func_87F00688(void) {
    func_87F005F0(0.0f, 0.0f);
}

u32 func_87F006AC(void) {
    return D_87F11768->state;
}

s32 func_87F006BC(void) {
    D_87F11768->state = 0;
    if (D_87F11768->flags & 1) {
        D_87F11768->state = 3;
    } else if (D_87F11768->flags & 2) {
        D_87F11768->timer -= 1;
        D_87F11768->count = D_87F11768->timer / D_87F11768->framesPerCount;
        D_87F11768->fraction = (f32)(D_87F11768->timer % D_87F11768->framesPerCount) / D_87F11768->framesPerCount;
        if (D_87F11768->timer % D_87F11768->framesPerCount == 0) {
            switch (D_87F11768->count) {
            case 0:
                D_87F11768->state = 3;
                D_87F11768->flags |= 1;
                D_87F11768->slots[0].flags |= 0x10000000;
                break;
            case 1:
                D_87F11768->state = 2;
                break;
            default:
                D_87F11768->state = 1;
                break;
            }
        }
    }
    func_87F0277C(&D_87F11768->pool);
    return D_87F11768->state;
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

extern void Font_Printf(s32 arg0, s32 arg1, const char *arg2, ...); // PORT: variadic as defined (Apple arm64 passes variadic arguments on the stack)
M2C_UNK Font_SetActive(M2C_UNK, M2C_UNK);            /* extern */
M2C_UNK Font_SetEnvColor(M2C_UNK, M2C_UNK, M2C_UNK, s32); /* extern */
M2C_UNK Font_ResetDrawState();                            /* extern */
extern M2C_UNK D_87F11430;
extern M2C_UNK D_87F11434;

void func_87F0085C(void) {
    s32 temp_a3;

    if (!(D_87F11768->flags & 1) && (D_87F11768->count < 4)) {
        Font_ResetDrawState();
        Font_SetActive(8, 0);
        Font_SetEnvColor(0xFF, 0xFF, 0, (s32) (D_87F11768->fraction * 255.0f));
        temp_a3 = D_87F11768->count;
        if (temp_a3 == 0) {
            Font_Printf(0x80, 0x6E, &D_87F11430, temp_a3);
            return;
        }
        Font_Printf(0x90, 0x6E, &D_87F11434, temp_a3);
    }
}
