#include "global.h"
#include "controller.h"
#include "fragment47.h"
#include <stdio.h>
#include <stdlib.h>
#include "72540.h"
#include "3EA20.h"
#include "3FBE0.h"
#include "38A00.h"
#include "BF50.h"
#include "audio_cue_dispatch.h"
#include "dp_intro.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
void GeoRender_AdvanceFrameCounter(void);
// PORT: MainPool_AllocState is declared in main_pool.h
// PORT: MainPool_FinalizeAllocation is declared in main_pool.h
void Audio_FadeOutMusic(s32);
// PORT: main_pool_get_available is declared in main_pool.h



/* mkdraft:func_86004840 begin */
extern f32 __sinf(f32);
extern f32 __cosf(f32);
extern void GeoCamera_SetPerspective(void *, f32, f32, f32);
extern void func_87C037C0(void *, void *);

s32 func_86004840(u8 *arg0, void *arg1) {
    f64 k;
    f32 s;
    f32 c;
    f64 b;

    if (arg0 != 2) {
        return 0;
    }
    s = __sinf((f32)((D_8600D840 * D_8600DFE0) / D_8600D848));
    c = __cosf((f32)((D_8600D850 * D_8600DFE0) / D_8600D858));
    k = *(f64 *)(D_8600DE30 + 0x1C0);
    b = *(f64 *)(D_8600DE30 + 0x1B8);
    GeoCamera_SetEyeAtUp(arg1, 0, (f32)(b + (f64)s * k),
                  (f32)((f64)c * k), 0.0f,
                  (f32)b, 0.0f, 0);
    GeoCamera_SetPerspective(arg1, (f32)D_8600DFD8, 64.0f, 32768.0f);
    if (D_8600D234 != 0) {
        func_87C037C0(D_8600D234 + 0x8150, arg1);
    }
    return 1;
}
/* mkdraft:func_86004840 end */

/* mkdraft:func_86004840_padding begin */
// Bytes at 0x86004960: the retail jr ra/nop stub between this function and
// func_86004968; no symbol covers that address. An unreferenced empty function
// compiles to those eight bytes and keeps the fragment layout (same convention
// as func_86004BC4_padding and func_860062E0_padding in this file).
void func_86004840_padding(void) {}
/* mkdraft:func_86004840_padding end */

void func_86004968(void *arg0) {
    typedef struct {
        u8 pad[0xAED0];
        f32 values[2][4][4];
    } Ctx;
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++) {
                ((Ctx *)arg0)->values[i][j][k] = 0.0f;
            }
        }
    }
}
extern s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation); // PORT: as defined in src/3FBE0.c
void func_860049B8(Func860049B8Context *arg0, f64 arg1) {
    s32 i;
    s32 j;
    s32 k;
    s32 frame;
    S1_unk_D_86002F58_004_000 *node;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = j + 1; k < 4; k++) {
                node = &gF47.links[i][j][k]; // PORT: the host link nodes (func_8600520C built them in gF47, not at +0x81D0)
                if (arg0->values[i][j][k] > 0.0f) {
                    frame = 16.0 - ((f64)(arg0->values[i][j][k] * 16.0f) / *(f64 *)(D_8600DE30 + 0x2D0));
                    ModelAnim_SetAnimation(node, 0);
                    ModelAnim_SetSpeed((u8 *)node, 0);
                    ModelAnim_SetFrame((u8 *)node, frame);
                    node->unk_000.unk_01 |= 1;
                    arg0->values[i][j][k] -= arg1;
                } else {
                    node->unk_000.unk_01 &= ~1;
                }
            }
        }
    }
}

void func_86004BC4(void) {}
void func_86004BC4_padding(void) {}

extern void func_86009D7C(void *, f64, f64, f64, s32);
extern void func_86009E54(void *, void *, f64, f64, s32);
extern f64 func_8600A144(void *);


void func_86004BD4(u8 *arg0)
{
    f64 scale;
    f64 d888;
    f64 d890;
    f64 distance;
    u8 *second;
    u8 *first;
    first = arg0 + 0x6668;
    second = arg0 + 0x66B8;
    scale = D_8600D860;
    // FAKE: the self-subtraction makes IDO put the held scale in $fs0 and the loaded
    // angle in $ft; written as a plain product the two mul.d operand slots come out
    // swapped. The extra terms emit no code and x - x is +0.0 for the finite angles
    // in this table, so the right operand is still scale.
    func_86009D7C(first, 0.0, D_8600D868, ((*((f64 *) (D_8600DE30 + 0x100))) * ((*((f64 *) (D_8600DE30 + 0x100))) - (*((f64 *) (D_8600DE30 + 0x100))) + scale)) / D_8600D870, 0);
    func_86009E54(second, first, D_8600D878 * (*((f64 *) (D_8600DE30 + 0x110))), ((*((f64 *) (D_8600DE30 + 0x108))) * ((*((f64 *) (D_8600DE30 + 0x108))) - (*((f64 *) (D_8600DE30 + 0x108))) + scale)) / D_8600D880, (*((u32 *) (D_8600DE30 + 0x218))) != 0);
    d888 = D_8600D888;
    d890 = D_8600D890;
    *((f64 *) (arg0 + 0x66E0)) = *((f64 *) (D_8600DE30 + 0x150));
    *((f64 *) (arg0 + 0x66F0)) = *((f64 *) (D_8600DE30 + 0x140));
    *((f64 *) (arg0 + 0x6690)) = *((f64 *) (D_8600DE30 + 0x158));
    *((f64 *) (arg0 + 0x66A0)) = *((f64 *) (D_8600DE30 + 0x148));
    *((Fragment47ModelBlock *) (arg0 + 0x6708)) = *((Fragment47ModelBlock *) first);
    *((Fragment47ModelBlock *) (arg0 + 0x6758)) = *((Fragment47ModelBlock *) second);
    *((f64 *) (arg0 + 0x6730)) = *((f64 *) (D_8600DE30 + 0x138));
    *((f64 *) (arg0 + 0x6780)) = *((f64 *) (D_8600DE30 + 0x130));
    *((f64 *) (arg0 + 0x6740)) = *((f64 *) (D_8600DE30 + 0x128));
    *((f64 *) (arg0 + 0x6790)) = *((f64 *) (D_8600DE30 + 0x120));
    *((Fragment47ModelBlock *) (arg0 + 0x67A8)) = *((Fragment47ModelBlock *) first);
    *((Fragment47ModelBlock *) (arg0 + 0x67F8)) = *((Fragment47ModelBlock *) second);
    *((f64 *) (arg0 + 0x67D0)) = d888;
    *((f64 *) (arg0 + 0x6820)) = d888;
    *((f64 *) (arg0 + 0x67E0)) = d890;
    *((f64 *) (arg0 + 0x6830)) = d890;
    *((f64 *) (D_8600DE30 + 0x188)) = *((f64 *) (arg0 + 0x66D0));
    distance = func_8600A144(second) - func_8600A0C8(second);
    *((f64 *) (D_8600DE30 + 0x180)) = distance;
    *((f64 *) (D_8600DE30 + 0x178)) = *((f64 *) (arg0 + 0x66B8));
    *((f64 *) (D_8600DE30 + 0x1A0)) = *((f64 *) (arg0 + 0x6680));
    distance = func_8600A144(first) - func_8600A144(second);
    *((f64 *) (D_8600DE30 + 0x198)) = distance;
    *((f64 *) (D_8600DE30 + 0x190)) = *((f64 *) (arg0 + 0x6668));
    *((f64 *) (arg0 + 0x6868)) = *((f64 *) (D_8600DE30 + 0x238));
    *((f64 *) (arg0 + 0x6878)) = *((f64 *) (D_8600DE30 + 0x260));
    *((f64 *) (arg0 + 0x6870)) = *((f64 *) (D_8600DE30 + 0x230));
    *((f64 *) (arg0 + 0x6880)) = *((f64 *) (D_8600DE30 + 0x270));
}

s32 func_86004E84(Func86004E84State *arg0) {
    s32 result;
    result = arg0->value == 2;
    if (result == 0) {
        result = arg0->value == 3;
    }
    return result;
}

extern f64 func_86009C58(void *, void *);
f64 func_86004EA8(void *arg0, void *arg1)
{
    if (func_86009C08(((u8 *) arg0) + 0x66B8, arg1) != 0)
    {
        return func_86009C58(((u8 *) arg0) + 0x66B8, arg1);
    }
    if (func_86009C08(((u8 *) arg0) + 0x6668, arg1) != 0)
    {
        return func_86009C58(((u8 *) arg0) + 0x6668, arg1);
    }
    return func_87C007DC(((u8 *) arg0) + 0x6848, arg1);
}

void func_86004F2C(void *arg0, void *arg1, Fragment47Vec3d *arg2)
{
    if (func_86009C08(((u8 *) arg0) + 0x66B8, arg1) != 0)
    {
        func_86009FB8(((u8 *) arg0) + 0x66B8, arg1, arg2);
    } else if (func_86009C08(((u8 *) arg0) + 0x6668, arg1) != 0)
    {
        func_86009FB8(((u8 *) arg0) + 0x6668, arg1, arg2);
    } else {
        *arg2 = *(Fragment47Vec3d *)((u8 *) arg0 + 0x6848);
    }
}

extern void *process_geo_layout(S1_MemoryBlock *pool, void *script);// PORT: as defined in game/src/40600.c
extern s32 ResourceManager_LoadTextureFile(u16 arg0);
extern s32 func_8600062C();
extern void func_87F00030(void);
extern void func_87F01870(void *arg0);
extern void func_87F01F34(void *);
extern void func_87F06EAC(s32, void *, void *);
extern void func_87F09EBC(void *arg0, void *arg1);
extern void func_87F0C650(void *arg0);
extern void func_87F0C694(void *arg0, s32 arg1);


Fragment47Host gF47;

Fragment47Player *Fragment47_PlayerOf(const void *object) {
    ptrdiff_t index = ((const u8 *)object - D_8600E110) / 0x1998;
    if (((const u8 *)object - D_8600E110) < 0 || index >= 4) {
        fprintf(stderr, "[fragment47] F47P of %p outside the player array (base %p)\n", object, (void *)D_8600E110);
        abort();
    }
    return &gF47.players[index];
}

void *F47Node_Field(S1_unk_D_86002F58_004_000 *n, s32 off) {
    switch (off) {
    case 0x00: case 0x01: case 0x02: case 0x03: return (u8 *)&n->unk_000 + off;
    case 0x14: return &n->unk_000.unk_14;
    case 0x18: return &n->animType;
    case 0x1A: return &n->modelId;
    case 0x1C: return &n->textureMode;
    case 0x1D: return &n->materialAlpha;
    case 0x1E: return &n->unk_01E.x;
    case 0x20: return &n->unk_01E.y;
    case 0x22: return &n->unk_01E.z;
    case 0x24: return &n->unk_024.x;
    case 0x28: return &n->unk_024.y;
    case 0x2C: return &n->unk_024.z;
    case 0x30: return &n->unk_030.x;
    case 0x34: return &n->unk_030.y;
    case 0x38: return &n->unk_030.z;
    case 0x3C: return &n->unk_03C;
    // unk_0A0 is a Color_RGBA8_u32 whose named bytes are reversed in memory on the host: N64 byte 0xA0 is r .. 0xA3 is a
    case 0xA0: return &n->unk_0A0.r;
    case 0xA1: return &n->unk_0A0.g;
    case 0xA2: return &n->unk_0A0.b;
    case 0xA3: return &n->unk_0A0.a;
    case 0xA6: return &n->poolIndex;
    case 0xA7: return &n->anchorCount;
    }
    if (off >= 0x60 && off < 0xA0 && (off & 3) == 0) {
        return (f32 *)&n->unk_060 + (off - 0x60) / 4;
    }
    fprintf(stderr, "[fragment47] model node offset 0x%X has no host field\n", off);
    abort();
}

void func_86004FDC(void *state, void *resource) {
    typedef struct { f64 values[8]; } StagePlanes;
    typedef struct { u8 b7 : 1; u8 b6 : 1; u8 b5 : 1; u8 b4 : 1; u8 b3 : 1; u8 b2 : 1; u8 b1 : 1; u8 b0 : 1; } StateFlags;

    s32 index;
    u8 *ptr;

    D_8600D234 = state;
    gF47.session = resource;
    ptr = (u8 *)state + 0xAF50;
    func_87F0C650(ptr);
    func_87F0D48C(&gF47.glow, ((u8 *)gF47.session), 0);
    if (*(u8 *)((u8 *)((u8 *)gF47.session) + 0x2180) == 4) {
        func_87F0C694(ptr, 0x14);
    }
    *(s32 *)((u8 *)state + 0x75BC) = 0;
    ResourceManager_LoadTextureFile(0xDF);
    ModelLibrary_InitLoadTable(NULL, &gF47.resources);
    func_80071A40(&gF47.resources, D_8600D760);
    {
        void *allocation;
        allocation = MainPool_AllocState(main_pool_get_available(), 0);
        gF47.geo = process_geo_layout(allocation, (void *)D_8600D238);
        MainPool_FinalizeAllocation(allocation);
    }
    func_8600CD10(gF47.models, ((u8 *)gF47.session));
    *(StagePlanes *)((u8 *)state + 0x6848) = *(StagePlanes *)D_8600D720;
    func_86004BD4(state);
    for (index = 0; index != 4; index++) {
        func_86002234((u8 *)state + index * 0x1998, index, (f32)*(f64 *)(D_8600DE30 + 0xF8),
                      func_8600062C, state);
        func_86001A58(&gF47.ambient[index], index);
    }
    func_87F00030();
    func_87F01870(((u8 *)gF47.session));
    func_87F01F34(((u8 *)gF47.session));
    func_87F06EAC(0x6D, &gF47.instructions, ((u8 *)gF47.session));
    func_87F09EBC(&gF47.panel, ((u8 *)gF47.session));
    ((StateFlags *)((u8 *)state + 0x75C0))->b6 = 0;
    ((StateFlags *)((u8 *)state + 0x75C0))->b5 = 1;
    ((StateFlags *)((u8 *)state + 0x75C0))->b7 = 0;
    *(u8 *)((u8 *)state + 0x75C1) = MathUtil_Random16() % 4;
    ((StateFlags *)((u8 *)state + 0x75C0))->b4 = 0;
    ((StateFlags *)((u8 *)state + 0x75C0))->b1 = 0;
    func_86004968(state);
}

/* mkdraft:func_8600520C begin */
extern void func_87F029B8(void *, u8);
extern void func_87F02CB0(void *, s32);
extern void func_86002470(u8 *object, unk_func_80071984 *resource_file, void **models);// PORT: as defined in game/src/fragments/hitmontop_game/fragment47_2471D0.c
extern void func_86001A60(Fragment47Ambient *arg0, void **arg1);// PORT: as defined in game/src/fragments/hitmontop_game/fragment47_2471D0.c
// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
extern void func_86007648(u8 *, s32);

// Model grid at +0x81D0: 2 sides x 4 x 4 entries of 0x168 bytes. This function
// touches the flag byte at +1 of an entry; the remainder is untouched padding.


// Rebuilds both sides' model and animation data, then every grid entry with
// j < k, then dispatches on the byte at *(arg0 + 0x7580) + 0x2180: mode 2 when
// that byte is 4, otherwise mode 0.
//
// Loop 1 runs until the running offset reaches 0xB60 (6 iterations of 0x2D8):
// func_86002470 re-creates a side's model, submodel, effect and overlay graph
// nodes from the resource file (+0x68A0) and the model array (+0x8128),
// func_86001A60 initializes the animation block that starts at +0x75C8, and the
// object advances 0x1998 per iteration.
//
// The do/while form and the statement order (offset, object, anim) are what put
// the animation addiu in the branch delay slot.
//
// Loop 2 walks i < 2, j < 4, k < 4 and acts only on j < k. Each selected entry
// is re-created by ModelRenderer_AttachDisplayObject, the handle from func_80071ADC (0xC7 on side 0,
// 0xC8 on side 1) is Model_InitDisplayObject's fourth argument, and flag bit 0 is cleared.
//
// The entry address is spelled as a cast of arg0 at each use. With a node
// pointer local the flag load shares the call argument's base (`lbu 1($s0)`);
// retail derives the flag address from a second base, element + 0x8000 with
// displacement 0x1D1, which also lets the ~1 mask live in $fp.
//
// The declaration order below is what produces the retail 0x60-byte frame with
// resource_file at 0x40(sp) and the arg0 home at 0x60(sp): IDO homes a register
// parameter at the frame size, so an order that changes the frame moves both.


void func_8600520C(u8 *arg0) {
    s32 i;
    s32 j;
    s32 k;
    u8 *object;
    void **models;
    unk_func_80071984 *resource_file;

    func_87F029B8(&gF47.badges, *(u8 *)(((u8 *)gF47.session) + 0x2182));
    func_87F02CB0(&gF47.twinkle, 0x63);
    object = arg0;
    resource_file = &gF47.resources;
    models = gF47.models;
    for (i = 0; i < 4; i++) {
        func_86002470(object, resource_file, models);
        func_86001A60(&gF47.ambient[i], models);
        object += 0x1998;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++) {
                if (j < k) {
                    ModelRenderer_AttachDisplayObject(&gF47.links[i][j][k]);
                    Model_InitDisplayObject(&gF47.links[i][j][k], 0, -1,
                                  func_80071ADC(resource_file, i > 0 ? 0xC8 : 0xC7));
                    gF47.links[i][j][k].unk_000.unk_01 &= ~1;
                }
            }
        }
    }
    if (*(u8 *)(((u8 *)gF47.session) + 0x2180) == 4) {
        func_86007648(arg0, 2);
        return;
    }
    func_86007648(arg0, 0);
}
/* mkdraft:func_8600520C end */

s32 func_860053F8(Func860053F8Record *arg0) {
    s32 i;

    for (i = 0; i < 3; i++) {
        if (arg0[i].value != arg0[i + 1].value) {
            return 0;
        }
    }
    return 1;
}

extern void func_86003EFC(void *arg0, s32 arg1);
extern void func_86007648(u8 *arg0, s32 arg1);
extern void func_87C00120(void *arg0, f64 arg1, f64 arg2, f64 arg3);
extern f64 func_86004EA8(void *arg0, void *arg1);
extern f32 __sinf(f32 arg0);
extern f32 __cosf(f32 arg0);


s32 func_86005434(u8 *arg0) {
    u8 *obj;
    s32 i;
    s32 count;
    s32 best;
    s32 min;
    s32 total;
    s32 index;
    s32 value;
    f32 angle;
    f32 sine;
    f32 cosine;
    f64 scale;
    f64 radius;

    best = 0;
    count = 0;
    index = (total = 0);
    min = *(s32 *)(D_8600DE30 + 0x208);
    if (*(s32 *)(arg0 + 0x7518) >= 4) {
        return 0;
    }
    if (!arg0) {
    } // FAKE: empty null check; without it saved registers s4-s6 rotate.
    i = 0;
    obj = (u8 *)arg0;
    do {
        i += 0x1998;
        if (*(s32 *)(obj + 0x1828) >= 7) {
            count++;
        } else {
            value = *(s32 *)(obj + 0x1814);
            if (value >= best) {
                best = value;
            }
        }
        obj += 0x1998;
    } while (i < 0x6660);
    if ((*(f64 *)(arg0 + 0x6888) < (f64)*(s32 *)(D_8600DE30 + 0x20C)) && (count < 3) &&
        (best < *(s32 *)(D_8600DE30 + 0x210))) {
        return 0;
    }
    if (func_860053F8((Func860053F8Record *)arg0) != 0) {
        i = 0;
        obj = (u8 *)arg0;
        do {
            *(f64 *)(obj + 0x17D0) = 0.0;
            if (*(s32 *)(obj + 0x1828) < 7) {
                func_86003EFC(obj, 8);
            }
            i += 0x1998;
            obj += 0x1998;
        } while (i != 0x6660);
    } else {
        i = 0;
        obj = (u8 *)arg0;
        do {
            *(f64 *)(obj + 0x17D0) = 0.0;
            if (*(s32 *)(obj + 0x1828) < 7) {
                if (*(s32 *)(obj + 0x1814) < best) {
                    func_86003EFC(obj, 8);
                } else {
                    value = *(s32 *)(obj + 0x1820);
                    if (value < min) {
                        min = value;
                    }
                }
            }
            i += 0x1998;
            obj += 0x1998;
            if (!obj) {
            } // FAKE: empty null check; without it saved registers rotate.
        } while (i < 0x6660);
        i = 0;
        obj = (u8 *)arg0;
        do {
            value = *(s32 *)(obj + 0x1828);
            if (value < 7) {
                if ((min >= *(s32 *)(obj + 0x1820)) || (D_8600E038 == 0)) {
                    if (value != 3) {
                        func_86003EFC(obj, 1);
                        func_86003EFC(obj, 2);
                        func_86003EFC(obj, 3);
                    }
                    func_86003EFC(obj, 6);
                    total++;
                } else {
                    func_86003EFC(obj, 8);
                }
            }
            i += 0x1998;
            obj += 0x1998;
        } while (i != 0x6660);
    }
    scale = D_8600D898;
    i = 0;
    obj = (u8 *)arg0;
    do {
        if (*(s32 *)(obj + 0x1828) == 6) {
            angle = ((((f32)index - ((f32)(total - 1) * 0.5f)) * D_8600D8A0) * 30.0f) / 180.0f;
            if (!(obj + 0x1878)) {
            } // FAKE: empty pointer check; without it register assignment changes.
            sine = __sinf(angle);
            cosine = __cosf(angle);
            radius = *(f64 *)(arg0 + 0x6670) * scale;
            func_87C00120(obj + 0x1878, (f64)sine * radius, 0.0, (f64)cosine * radius);
            *(f64 *)(obj + 0x1880) =
                (*(f64 *)(obj + 0x17C8) - func_86004EA8((void *)arg0, obj + 0x1878)) +
                *(f64 *)(obj + 0x1880);
            index++;
        }
        i += 0x1998;
        obj += 0x1998;
    } while ((u32)i != 0x6660u);
    if (*(u8 *)(((u8 *)gF47.session) + 0x2180) == 4) {
        *(u8 *)(arg0 + 0x75C0) = (*(u8 *)(arg0 + 0x75C0) & 0xFF) | 0x80; // FAKE: the 0xFF mask is an arithmetic nop on a value already zero-extended to u8.
    } else {
        func_86007648(arg0, 4);
    }
    return 1;
}

extern void func_86007D98(void *arg0, f64 arg1, f64 arg2, f64 arg3);
extern f64 func_8600853C(void *arg0, void *arg1, f64 arg2, f64 arg3, void *arg4);
extern void func_86009674(void *arg0, void *arg1, f64 arg2);


void func_860057D0(u8 *arg0, f64 arg1) {
    f64 zero;
    f64 axis[3];
    f64 vec[3];
    f32 var84;
    f32 var80;
    s32 i;
    s32 j;

    zero = 0.0;
    func_87C00120(axis, zero, -D_8600DEB0 * D_8600D8A8, D_8600D8B0 * D_8600DEB0);
    for (i = 0; i < 4; i++) {
        func_860095B8(gF47.ambient[i].body, arg1);
    }
    for (i = 0; i < 4; i++) {
        var84 = 0.0f;
        var80 = 0.0f;
        func_86001CE8(&gF47.ambient[i], &var84, &var80);
        func_86007D98(gF47.ambient[i].body, var84, var80, arg1);
    }
    for (i = 0; i < 4; i++) {
        func_86009260(gF47.ambient[i].body, arg1, D_8600D780, 1, vec);
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i != j) {
                func_8600853C(gF47.ambient[i].body,
                              gF47.ambient[j].body,
                              arg1, 5.0, vec);
            }
            // FAKE: dead mention of arg0 that fixes uopt's walk so arg0 is $s3 and anim is $s4.
            if (!arg0) {
            }
        }
    }
    for (i = 0; i < 4; i++) {
        // FAKE: constant-folded dead-if that gives zero a callee-saved FPR slot without emitting code.
        if (zero == 0.0) {
        }
        func_86009674(gF47.ambient[i].body, axis, arg1);
    }
}

/* mkdraft:func_86005A00 begin */

// Direction deltas: 64 along an axis, 64/sqrt(2) = 45.255 diagonally.
// 0x100/0x200 select +x/-x, 0x800/0x400 select +y/-y; with no axis bit set
// the direction is (0, +-64).
//
// The value pairs are block-scoped temporaries. IDO allocates a temporary
// pair per block and reuses the lowest free pair, which reproduces the retail
// register usage: $f0/$f2 in the 0x800 cases and 0x400&0x100 ($f2 alone for
// 0x400&0x200), $f4/$f6 in the 0x800-only and 0x200-only cases, $f8/$f10 in
// 0x400-only and the first s16 conversion, $f16/$f18 in 0x100-only and the
// second conversion.


void func_86005A00(void *arg0, f32 *arg1, f32 *arg2) {
    s32 temp_v0;

    temp_v0 = *(u16 *)((u8 *)arg0 + 6);
    if (temp_v0 & 0xF00) {
        if (temp_v0 & 0x800) {
            if (temp_v0 & 0x100) {
                {
                    f32 a = D_8600D8B8;
                    *arg1 = a;
                    *arg2 = a;
                }
                return;
            }
            if (temp_v0 & 0x200) {
                // The first value loaded is the one that goes to *arg2.
                {
                    f32 a = D_8600D8BC, b = D_8600D8C0;
                    *arg1 = b;
                    *arg2 = a;
                }
                return;
            }
            {
                f32 a = 0.0f, b = 64.0f;
                *arg1 = a;
                *arg2 = b;
            }
            return;
        }
        if (temp_v0 & 0x400) {
            if (temp_v0 & 0x100) {
                {
                    f32 a = D_8600D8C4, b = D_8600D8C8;
                    *arg1 = a;
                    *arg2 = b;
                }
                return;
            }
            if (temp_v0 & 0x200) {
                {
                    f32 a = D_8600D8CC, b = D_8600D8CC;
                    *arg1 = a;
                    *arg2 = b;
                }
                return;
            }
            {
                f32 a = 0.0f, b = -64.0f;
                *arg1 = a;
                *arg2 = b;
            }
            return;
        }
        if (temp_v0 & 0x100) {
            {
                f32 a = 64.0f, b = 0.0f;
                *arg1 = a;
                *arg2 = b;
            }
            return;
        }
        if (temp_v0 & 0x200) {
            {
                f32 a = -64.0f, b = 0.0f;
                *arg1 = a;
                *arg2 = b;
            }
        }
    } else {
        *arg1 = (f32) *(s16 *)((u8 *)arg0 + 2);
        *arg2 = (f32) *(s16 *)((u8 *)arg0 + 4);
    }
}
/* mkdraft:func_86005A00 end */

/* mkdraft:func_86005B3C begin */
extern s32 ModelAnim_SetAnimation(S1_unk_D_86002F58_004_000 *object, s32 animation); // PORT: as defined in src/3FBE0.c

extern s32 D_8600E0DC;
extern f64 D_8600E100;


void func_86005B3C(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4) {
    S1_unk_D_86002F58_004_000 *node;

    if (D_8600E0DC != 0) {
        node = &gF47.links[0][arg1][arg2];
        node->unk_024.x = (f32) *(f64 *)(arg3 + 0);
        node->unk_024.y = (f32) *(f64 *)(arg3 + 8);
        node->unk_024.z = (f32) *(f64 *)(arg3 + 0x10);
        ModelAnim_SetAnimation(node, 0);
        node->unk_000.unk_01 |= 1;
        ((f32 *)(arg0 + arg1 * 16 + arg2 * 4 + 0x8000))[0xBB4] = (f32) D_8600E100;
        if (arg4 != 0) {
            node = &gF47.links[1][arg1][arg2];
            node->unk_024.x = (f32) *(f64 *)(arg3 + 0);
            node->unk_024.y = (f32) *(f64 *)(arg3 + 8);
            node->unk_024.z = (f32) *(f64 *)(arg3 + 0x10);
            ModelAnim_SetAnimation(node, 0);
            node->unk_000.unk_01 |= 1;
            ((f32 *)(arg0 + arg1 * 16 + arg2 * 4 + 0x8000))[0xBC4] = (f32) D_8600E100;
        }
    }
}
/* mkdraft:func_86005B3C end */

void func_86005CB4(u8 *state, f64 step, s32 enabled)
{
    extern s32 func_860031C8(void *);
    extern s32 func_860022F8(void *);
    extern void func_86003868(u8 *, u8 *, void *, f64);
    extern s32 func_8600472C(void *);
    extern f64 func_860086A4(void *, void *, f64, f64, void *, s32, s32);
    extern f64 func_860091F4(void *, f64, void *, f64, void *);
    extern s32 func_86009C08(void *, void *);
    extern void *func_87C002A8(void *, void *, f64);
    extern f64 func_8600853C(void *arg0, void *arg1, f64 arg2, f64 arg3, void *arg4);
    extern OSMesgQueue D_800CE100;
    // func_87C03B60 writes two signed screen coordinates per contact.
    //@src/fragments/48/fragment48_2597B0.c
    typedef struct {
        u8 prefix[0x8138];
        s8 events[12][2];
    } Fragment47SimulationEvents;

    typedef struct {
        u8 before_duration[0x17D0];
        f64 stationary_delay;
        u8 before_presence[0x1868 - 0x17D8];
        s32 present;
        u8 tail[0x1998 - 0x186C];
    } Fragment47EntryActor;
    f64 point[3];
    u8 *players[5];
    ControllerState *controller;
    f64 impact;
    f64 separation;
    f64 boundary;
    s32 count;
    s32 event_count;
    s32 buttons;
    s32 mode;
    s32 first_active;
    s32 second_active;
    s32 audible;
    f32 axis_x;
    f32 axis_y;
    u8 **left;
    u8 **right;
    u8 *player;
    u8 *other;
    u8 *group;
    f32 converted[3];
    Fragment47Vec3d acceleration;
    u8 *curve;
    s32 player_state;
    s32 audible_result;
    count = 0;
    event_count = 0;
    for (mode = 0; mode < 4; mode++) {
        if (((Fragment47EntryActor *)state)[mode].present != 0) { players[count++] = ((u8 *)&((Fragment47EntryActor *)state)[mode]); }
    }
    players[count] = 0;
    for (left = players; (*left) != 0; left++)
    {
        for (right = left + 1; (*right) != 0; right++)
        {
            first_active = ((*((s32 *) ((*left) + 0x186C))) == 0) && ((*((f64 *) ((*left) + 0x17D0))) <= 0.0);
            second_active = ((*((s32 *) ((*right) + 0x186C))) == 0) && ((*((f64 *) ((*right) + 0x17D0))) <= 0.0);
            if (first_active || second_active)
            {
                func_860086A4(*left, *right, step, 0.1, point, first_active, second_active);
            }
        }

    }

    controller = D_800CE060;
    player = (u8 *) state;
    do
    {
        buttons = (*controller).buttonsPressed & 0xA000;
        if (func_860031C8(player))
        {
            func_86005A00(controller, &axis_x, &axis_y);
            if (F47P(player)->inputCallback != NULL)
            {
                axis_x = 0.0f;
                axis_y = 0.0f;
                buttons = ((s32 (*)(void *, f32 *, f32 *))F47P(player)->inputCallback)(player, &axis_x, &axis_y);
            }
            func_86007D98(player, axis_x, axis_y, step);
            *((f32 *) (player + 0x1800)) = axis_x;
            *((f32 *) (player + 0x1804)) = axis_y;
        }
        // IDO schedules this controller tail together with the integration loop.
        if (buttons)
        {
            func_860022F8(player); } controller++; player += 6552; } while (((u8 *) controller) != ((u8 *) (&D_800CE060[4])) /* PORT: array end, D_800CE100 is not adjacent on the host */); for (left = players; (*left) != 0; left++) { func_860095B8(*left, step); }
    for (left = players; (*left) != 0; left++)
    {
        mode = 0;
        if ((*((s32 *) ((*left) + 0x1828))) >= 7) {
            mode = 2;
            goto configuration_selected;
        }
        if (((*((s32 *) ((*left) + 0x1828))) == 3) && ((*((f64 *) ((*left) + 0x17D0))) > 0.0) &&
            ((*((s32 *) ((*left) + 0x1898))) != 0)) {
            mode = 1;
        }
    configuration_selected:
        player_state = mode * 160;
        group = ((u8 *) state) + player_state;
        curve = group + 0x6668;
        if (func_86009C08(curve, *left))
        {
            func_860091F4(*left, step, group + 0x66B8, 0.0, point);
            boundary = (*((s32 *) (group + 0x6700))) ? (0.0) : (*((f64 *) (group + 0x66C0)));
            func_860091F4(*left, step, curve, boundary, point);
        }
        else
        {
            func_86009260(*left, step, ((u8 *) state) + 0x6848, 1, point);
        }
    }

    for (left = players; (*left) != 0; left++)
    {
        for (right = left + 1; (*right) != 0; right++)
        {
            player = *left;
            separation = *((f64 *) (D_8600DE30 + 0x118));
            if (!(*((s32 *) (player + 0x186C)))) continue;
            other = *right;
            if (!(*((s32 *) (other + 0x186C)))) continue;
            {
                if (((*((f64 *) (player + 0x17E0))) > 0.0) || ((*((f64 *) ((*right) + 0x17E0))) > 0.0))
                {
                    separation = *((f64 *) (D_8600DE30 + 0x168));
                }
                if (((*((f64 *) (player + 0x17E0))) > 0.0) && ((*((f64 *) ((*right) + 0x17E0))) > 0.0))
                {
                    separation = *((f64 *) (D_8600DE30 + 0x170));
                }
                impact = func_8600853C(player, *right, step, separation, point);
                if (impact > 0.0)
                {
                    func_87C03B60(((u8 *) state) + 0x8150, func_87C007B0(converted, point), &((Fragment47SimulationEvents *) state)->events[event_count++]);
                    if (enabled)
                    {
                        func_86003868(*left, *right, &((Fragment47SimulationEvents *) state)->events[event_count++], impact);
                        audible_result = func_8600472C(*left);
                        audible = audible_result || func_8600472C(*right);
                        func_86005B3C((u8 *) state, *((s32 *) ((*left) + 0x1810)), *((s32 *) ((*right) + 0x1810)), (u8 *) point, audible);
                    }
                }
            }
        }

    }

    for (left = players; (*left) != 0; left++)
    {
        if ((*((s32 *) ((*left) + 0x1828))) >= 7)
        {
            func_86004F2C((u8 *) state, *left, &acceleration);
            func_87C002A8(&acceleration, &acceleration, -(*((f64 *) (D_8600DE30 + 0x80))));
        }
        else
        {
            func_87C00120(&acceleration, 0.0, -(*((f64 *) (D_8600DE30 + 0x80))), 0.0);
        }
        func_86009674(*left, &acceleration, step);
    }

}

s32 func_860062E0(s32 arg0, u16 arg1) {
    if (D_800CE060[0].buttonsPressed & arg1) {
        return 1;
    }
    return 0;
}
void func_860062E0_padding(void) {}


void func_86006318(u8 *arg0) {
    s32 i;

    for (i = 0; i < 4; i++) {
        func_86001AFC(&gF47.ambient[i]);
    }
}

extern void func_800278C0(u16, u8, void *, f32);
void func_86006364(u8 *arg0) {
    s32 i;
    u8 *obj;
    f32 pos[3];
    void *data;

    data = ((S1_GraphNode *)gF47.instructions.geo)->unk_0C;
    func_87C037C0((u8 *)arg0 + 0x8150, data);
    for (i = 0; i < 4; i++) {
        if (gF47.ambient[i].active != 0) {
            obj = (u8 *)arg0 + i * 0x1998 + 0x1890;
            func_87C03B60((u8 *)arg0 + 0x8150, func_87C007B0(pos, gF47.ambient[i].body), obj);
            func_800278C0(0x4401, i, obj, 1.25f);
        }
    }
}

extern s32 func_87F08208(void *);
extern u8 StageContext_GetFadeMode(void);
extern void func_860057D0(u8 *, f64);
extern void func_86006364(u8 *);
void func_86006448(u8 *arg0) {
    typedef struct { unsigned int enabled : 1; unsigned int rest : 7; } Flags;
    s32 i;

    func_86006318(arg0);
    func_86006364(arg0);
    if (StageContext_GetFadeMode() == 0) {
        switch (func_87F08208(&gF47.instructions)) {
            case 1:
                func_86007648(arg0, 1);
                break;
            case 2:
                ((Flags *)(arg0 + 0x75C0))->enabled = 1;
                Audio_PlayCue(3);
                break;
        }
    }
    for (i = 0; i < *(s32 *)D_8600DE30; i++) {
        func_860057D0(arg0, *(f64 *)(arg0 + 0x6890) / *(s32 *)D_8600DE30);
    }
}

void func_86006538(u8 *arg0) {
    s32 count;
    s32 i;

    func_86006318(arg0);
    func_86006364(arg0);
    if (StageContext_GetFadeMode() == 1) {
        func_86007648(arg0, 2);
    }
    count = *(s32 *)D_8600DE30;
    i = 0;
    if (count > 0) {
        do {
            func_860057D0(arg0, *(f64 *)((u8 *)arg0 + 0x6890) / (f64)count);
            count = *(s32 *)D_8600DE30;
            i++;
        } while (i < count);
    }
}

extern s32 func_87F01A40(void);
s32 func_860065E8(u8 *arg0) {
    typedef struct { u8 b7 : 1; u8 b6 : 1; u8 b5 : 1; u8 b4 : 1; u8 rest : 4; } StateFlags;
    s32 state;
    switch (state = func_87F01A40()) {
        case 3:
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b5 = 1;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b7 = 1;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b4 = 1;
            return 1;
        case 4:
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b5 = 0;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b7 = 1;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b4 = 1;
            return 1;
    }
    //!bug: no return value when the result is neither 3 nor 4
    return state; // PORT: v0 still holds func_87F01A40's result
}

extern void func_86005CB4(u8 *, f64, s32);
extern s32 func_87F006AC(void);
extern void func_87F006BC(void);
extern s32 func_87F00930(void);
extern void Audio_PlayDefaultSound(s32);
void func_8600666C(u8 *state) {
    s32 count;
    s32 i;

    if ((func_860065E8(state) == 0) && (func_87F00930() == 0)) {
        func_87F006BC();
        count = *(s32 *)D_8600DE30;
        i = 0;
        if (count > 0) {
            do {
                func_86005CB4(state, *(f64 *)((u8 *)state + 0x6890) / (f64)count, 1);
                count = *(s32 *)D_8600DE30;
                i++;
            } while (i < count);
        }
        switch (func_87F006AC()) {
            case 1:
                Audio_PlayDefaultSound(12032);
                break;
            case 2:
                Audio_PlayDefaultSound(12033);
                break;
            case 3:
                func_86007648(state, 3);
                break;
            case 0:
            case 4:
            case 5:
            case 6:
                break;
        }
    }
}

extern void func_860076EC(u8 *);
extern s32 func_860065E8(u8 *);
extern void Audio_RequestTempoRamp(s32);
void func_86006774(u8 *arg0) {
    s32 count;
    s32 i;
    func_860076EC(arg0);
    if ((func_860065E8(arg0) == 0) && (func_87F00930() == 0)) {
        func_87F006BC();
        *(f64 *)(arg0 + 0x6888) += *(f64 *)(arg0 + 0x6890);
        for (i = 0; i < (count = *(s32 *)D_8600DE30); i++) {
            func_86005CB4(arg0, *(f64 *)(arg0 + 0x6890) / (f64)count, 1);
        }
        func_86005434(arg0);
        if ((f64)*(s32 *)(D_8600DE30 + 0x20C) - *(f64 *)(arg0 + 0x6888) < 30.0) {
            Audio_RequestTempoRamp(4);
            *(u8 *)(arg0 + 0x75C0) = (*(u8 *)(arg0 + 0x75C0) & 0xFF) | 4;
        }
    }
}

extern void Fragment64_StartPlayerPanel(void *, void *, s32, s32, s32, s32, s32); // PORT: void * where the definition takes a pointer
void func_8600688C(u8 *arg0) {
    s32 flags[4];
    s32 all;
    s32 i;

    all = 1;
    for (i = 0; i < 4; i++) {
        flags[i] = (*(s32 *)(arg0 + i * 0x1998 + 0x1828) == 6) || (*(s32 *)(arg0 + i * 0x1998 + 0x1828) == 5);
        all = all && flags[i];
    }
    if (all) {
        Fragment64_StartPlayerPanel(&gF47.panel, ((u8 *)gF47.session), 1, 0, 0, 0, 0);
    } else {
        Fragment64_StartPlayerPanel(&gF47.panel, ((u8 *)gF47.session), 1, flags[0], flags[1], flags[2], flags[3]);
    }
}

extern s32 Fragment64_UpdateBounceAndConfirm(void *);

void func_86006964(u8 *state) {
    s32 i;
    s32 active;
    u8 *player;
    s32 player_index;

    i = 0;
    if (*(s32 *)D_8600DE30 > 0) {
        do {
            func_86005CB4(state, *(f64 *)((u8 *)state + 0x6890) / (f64)*(s32 *)D_8600DE30, 0);
            i++;
        } while (i < *(s32 *)D_8600DE30);
    }
    if (((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_27) {
        if (Fragment64_UpdateBounceAndConfirm(&gF47.panel)) {
            if ((((u8 *)gF47.session))[0x2180] == 1) {
                ((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_31 = 1;
                ((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_29 = 0;
            } else {
                func_86007648(state, 5);
            }
        }
    } else {
        active = 0;
        for (i = 0; i < 4; i++) {
            player = (u8 *)state + i * 6552;
            if (*(s32 *)(player + 0x1828) < 4) {
                active++;
                ((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_27 =
                    ((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_27 ||
                    (F47P(player)->anim.animation == 9); // PORT: N64 +0x17B4 = anim player (+0x17A0) animation
            }
        }
        if (active <= 0) {
            ((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_27 = 1;
        }
        if (((Fragment47Mode4Flags *)((u8 *)state + 0x75C0))->bit_27) {
            for (player_index = 0; player_index != 4; player_index++) {
                player = (u8 *)state + player_index * 6552;
                if (*(s32 *)(player + 0x1828) == 8) {
                    func_86003EFC(player, 7);
                }
            }
            func_8600688C((u8 *)state);
            for (i = 0; i != 4; i++) {
                player = (u8 *)state + i * 6552;
                if ((*(s32 *)(player + 0x1828) == 4) && (F47P(player)->anim.sequence == NULL)) { // PORT: N64 +0x17A0 is the host anim player
                    func_87C01E30(&F47P(player)->anim, D_8600D7F0, 1);
                }
            }
        }
    }
}

extern s32 func_87F02104(void);
void func_86006C30(u8 *arg0) {
    typedef struct { u8 b7 : 1; u8 b6 : 1; u8 b5 : 1; u8 b4 : 1; u8 rest : 4; } StateFlags;
    s32 count;
    s32 i;

    count = *(s32 *)D_8600DE30;
    i = 0;
    if (count > 0) {
        do {
            func_86005CB4(arg0, *(f64 *)((u8 *)arg0 + 0x6890) / (f64)count, 0);
            count = *(s32 *)D_8600DE30;
            i++;
        } while (i < count);
    }
    switch (func_87F02104()) {
        case 1:
            func_86007648(arg0, 6);
            break;
        case 2:
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b7 = 1;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b5 = 1;
            break;
        case 3:
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b7 = 1;
            ((StateFlags *)((u8 *)arg0 + 0x75C0))->b5 = 0;
            break;
    }
}

extern void StageFade_StartFromOpaque(s32);
u8 StageContext_GetFadeMode();

void func_86006D24(u8 *arg0) {
    if (StageContext_GetFadeMode() == 1) {
        StageFade_StartFromOpaque(0xA);
        func_86007648(arg0, 0);
    }
}


extern s32 func_80008970(void);
extern void func_860033E8(void *);
extern s32 func_87F0C6F4(void *);

void func_86006D64(u8 *state) {
    s32 value;
    s32 refresh_rate;
    s32 offset;

    value = func_80008970();
    refresh_rate = Display_GetRefreshRate();
    *(f64 *)((u8 *)state + 0x6890) = ((f64)value / (f64)refresh_rate) * D_8600DE38;
    (*(s32 *)((u8 *)state + 0x75BC))++;
    if (func_860062E0(*(u8 *)(((u8 *)gF47.session) + 0x2182), 0x20)) {
        value = ((Fragment47DispatchFlags *)((u8 *)state + 0x75C0))->bit_30;
        value = !value;
        ((Fragment47DispatchFlags *)((u8 *)state + 0x75C0))->bit_30 = value;
    }
    func_87F0D5B8(&gF47.glow);
    switch (*(s32 *)((u8 *)state + 0x7518)) {
        case 0:
            func_86006448(state);
            return;
        case 1:
            func_86006538(state);
            return;
        case 2:
            func_8600666C(state);
            break;
        case 3:
            func_86006774(state);
            break;
        case 4:
            func_86006964(state);
            break;
        case 5:
            func_86006C30(state);
            break;
        case 6:
            func_86006D24(state);
            break;
    }
    if ((*(s32 *)((u8 *)state + 0x7518) >= 2) && (func_87F00930() == 0)) {
        for (offset = 0; offset < 26208; offset += 6552) {
            func_860033E8((u8 *)state + offset);
        }
    }
    if ((((Fragment47DispatchFlags *)((u8 *)state + 0x75C0))->bit_31 == 0) &&
        (func_87F0C6F4((u8 *)state + 0xAF50) != 0)) {
        ((Fragment47DispatchFlags *)((u8 *)state + 0x75C0))->bit_31 = 1;
        ((Fragment47DispatchFlags *)((u8 *)state + 0x75C0))->bit_25 = 1;
    }
}

// PORT: ResourceManager_GetTexture is declared in port_types.h
// PORT: Texture_Draw is declared in port_types.h
extern void Geo_RenderRootNode(u8 *node);// PORT: as defined in game/src/39C70.c
extern void func_8600AB6C(s32, s32, void *);
extern void func_86000C6C(u8 *, s32, void *, f32, f32);
extern void func_86000CCC(u8 *);
extern Vec3f D_8600D2C0;
extern s32 D_8600E03C;
extern void func_8600B474(s32 arg0, u32 hold_animation);// PORT: as defined in game/src/fragments/hitmontop_game/fragment47_2507E0.c
extern void func_87F07FE8(void *);
extern void func_87F01D44(void);
extern void func_87F0A5BC(void *);
extern void func_87F022F0(void);
extern void func_87F0C88C(void *);


void func_86006F20(u8 *arg0) {
    s32 i;
    u8 *p;
    Gfx *g;
    f32 alpha;
    s32 delta;
    Vec3f vec;
    f32 pos[4];


    g = D_800D0510++;
    gSPDisplayList(g, D_80094E38);
    g = D_800D0510++;
    gDPSetRenderMode(g, 0, 0x0F0A7008);
    Texture_Draw(0, 0, ResourceManager_GetTexture(0xDF, 0), 0, 0);
    gSPDisplayList(D_800D0510++, D_80094F50); /* PORT: was a hand-built G_DL storing a (u32) host pointer */
    func_860049B8((Func860049B8Context *)arg0, *(f64 *)(arg0 + 0x6890));
    if (*(s32 *)(arg0 + 0x7518) >= 2) {
        if (func_87F00930() == 0) {
            GeoRender_AdvanceFrameCounter();
        }
        Geo_RenderRootNode(((u8 *)gF47.geo));
        i = 0;
        if ((*(u8 *)(((u8 *)gF47.session) + 0x2180) == 4) == 0) {
            for (i = 0; i < 4; i++) {
                func_8600AB6C(i, (*(u8 *)(((u8 *)gF47.session) + 0x2182) & (1 << i)) == 0, &gF47.glow);
            }
            for (i = 0; i < 4; i++) {
                func_8600AE6C(arg0 + i * 0x1998);
            }
        }
        if (func_87F00930() == 0) {
            for (i = 0; i < 4; i++) {
                alpha = -1.0f;
                vec = D_8600D2C0;
                if ((*(s32 *)(arg0 + i * 0x1998 + 0x1828) == 4U && F47P(arg0 + i * 0x1998)->anim.sequence == NULL) ||
                    (*(s32 *)(arg0 + i * 0x1998 + 0x1828) == 3 && *(f64 *)(arg0 + i * 0x1998 + 0x17F0) > 0.0)) {
                    alpha = func_87C039D4(arg0 + 0x8150, func_87C007B0((f32 *)&pos, arg0 + i * 0x1998), (f32 *)&vec);
                }
                func_86000C6C(arg0 + 0x189C + i * 0x1998, *(s32 *)(arg0 + i * 0x1998 + 0x1818), &vec, alpha, (f32)(*(f64 *)(arg0 + i * 0x1998 + 0x17F0) / D_8600DF20));
            }
        }
        for (i = 0; i < 4; i++) {
            func_86000CCC(arg0 + 0x189C + i * 0x1998);
        }
        if ((*(u8 *)(((u8 *)gF47.session) + 0x2180) == 4) == 0) {
            delta = (s32)((f64)D_8600E03C - *(f64 *)(arg0 + 0x6888));
            if (delta != ((struct { u8 pad[0xAF5C]; s32 x; } *)arg0)->x) {
                if (delta != 0) {
                    if (delta == 1 || delta == 2 || delta == 3) {
                        Audio_PlayDefaultSound(0xCF00);
                    }
                } else {
                    Audio_PlayDefaultSound(0xCF06);
                }
                ((struct { u8 pad[0xAF5C]; s32 x; } *)arg0)->x = delta;
            }
            func_8600B474(delta, func_87F00930());
        }
    }
    switch (*(s32 *)(arg0 + 0x7518)) {
        case 0:
        case 1:
            func_87F07FE8(&gF47.instructions);
            break;
        case 2:
            if (func_87F00930() != 0) {
                func_87F01D44();
            }
            break;
        case 3:
            if (func_87F00930() != 0) {
                func_87F01D44();
            }
            break;
        case 4:
            {
                typedef struct {
                    u8 pad[0x75C0];
                    u32 a : 4;
                    u32 b : 1;
                    u32 c : 27;
                } S;
                if (((S *)arg0)->b) {
                    func_87F0A5BC(&gF47.panel);
                }
            }
            break;
        case 5:
        case 6:
            func_87F022F0();
            break;
    }
    func_87F0C88C(arg0 + 0xAF50);
}

extern void func_86001B1C(Fragment47Ambient *arg0);
void func_86007300(u8 *arg0) {
    s32 i;

    for (i = 0; i < 4; i++) {
        func_86001B1C(&gF47.ambient[i]);
    }
}


extern void StageContext_SetClearColor(s32);
extern void StageFade_StartFromTransparent(s32);
extern void Audio_PlayDefaultSound(s32);
void func_8600734C(u8 *arg0) {
    s32 i;
    Fragment47Ambient *selected;

    selected = &gF47.ambient[((s32)MathUtil_Random16() % 12) / 3];
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromTransparent(20);
    for (i = 0; i < 4; i++) {
        func_86001BFC(&gF47.ambient[i]);
    }
    *(s32 *)(selected->body + 0x138) = *(f64 *)(selected->body + 0x120) < *(f64 *)selected->body;
    Audio_FadeOutMusic(40);
    Audio_PlayDefaultSound(0xCF0B);
}

/* mkdraft:func_86007428 begin */
extern void func_87F00688();
void func_86004BD4(u8 *arg0);
extern void func_86004968();
extern void func_860021C4(u8 *arg0, s32 arg1, f32 arg2, void *arg3, void *arg4);// PORT: as defined in game/src/fragments/hitmontop_game/fragment47_2471D0.c

// Four stage slots of stride 0x1998; D_8600DE30+0x214 is the first slot that
// func_86003EFC(ptr, 7) still has to run on, and 0x6660 is 4 slots.


void func_86007428(u8 *arg0) {
    s32 i;
    s32 offset;
    u8 *ptr;
    void *callback;
    void *node;
    *(f64 *)(arg0 + 0x6888) = 0.0;
    *(u8 *)(arg0 + 0x75C0) &= 0xFF7F;
    *(f64 *)(arg0 + 0x6898) = 0.0;
    StageContext_SetClearColor(0xFFFF);
    StageFade_StartFromOpaque(0x14);
    func_87F00688();
    func_86004BD4(arg0);
    func_86004968(arg0);
    offset = 0;
    for (i = 0; i < 4; i++) {
        node = ((u8 *)gF47.session);
        callback = (*(u8 *)((u8 *)node + 0x2182) & (1 << i) &&
                    (*(u8 *)((u8 *)node + 0x2180) == 4) == 0) ? NULL : &func_8600062C;
        func_860021C4(arg0 + offset, i, (f32)*(f64 *)(D_8600DE30 + 0xF8), callback, arg0);
        offset += 0x1998;
    }
    i = *(s32 *)(D_8600DE30 + 0x214);
    if (i < 4) {
        offset = i * 0x1998;
        ptr = arg0 + offset;
        do {
            func_86003EFC(ptr, 7);
            offset += 0x1998;
            ptr += 0x1998;
        } while (offset != 0x6660);
    }
    *(s8 *)(arg0 + 0x75C1) = MathUtil_Random16() % 4;
    *(s32 *)(arg0 + 0xAF5C) = 0x15F90;
}
/* mkdraft:func_86007428 end */

extern void Audio_PlayMusic(s32);
void func_860075A8(void *arg0) {
    Audio_PlayMusic(0x21);
    func_86004968(arg0);
    (*(u8 *)((u8 *)(arg0) + (0x75C0))) = (u8) ((*(u8 *)((u8 *)(arg0) + (0x75C0))) & 0xFFFB);
}

extern void func_87F02328();
void func_860075E4(void *arg0) {
    (*(u8 *)((u8 *)(arg0) + (0x75C0))) = (u8) ((*(u8 *)((u8 *)(arg0) + (0x75C0))) & 0xFFF7);
    func_86004968(arg0);
    func_87F02328();
}

extern void StageContext_SetClearColor(s32); extern void StageFade_StartFromTransparent(s32);
void func_86007614(void *arg0) { StageContext_SetClearColor(1); StageFade_StartFromTransparent(0xA); }

void func_86007640(u8 *arg0) {}

extern void func_86007300(u8 *);
extern void func_8600734C(u8 *);
extern void func_86007428(u8 *);

void func_86007648(u8 *arg0, s32 arg1) {
    *(s32 *)(arg0 + 0x7518) = arg1;
    switch (arg1) {
        case 0:
            func_86007300(arg0);
            break;
        case 1:
            func_8600734C(arg0);
            break;
        case 2:
            func_86007428(arg0);
            break;
        case 3:
            func_860075A8((void *)arg0);
            break;
        case 4:
            func_860075E4((void *)arg0);
            break;
        case 6:
            func_86007614((void *)arg0);
            break;
        case 5:
            func_86007640((u8 *)arg0);
            break;
    }
}

/* mkdraft:func_860076EC begin */

// D_8600D2CC holds 16-byte records, four per row. The double subscript scales
// the row by 0x40 and the record by 0x10 and adds each to the table address
// separately, which keeps the table address in rs of the first add; a flat
// byte table produces the same sums with the operands commuted. The
// 0x8600D2CC..0x8600D3CC extent (0x100 bytes) is 4 * 4 * 16.
//@{asm/us/data/fragments/47/fragment47_data.data.s}


void func_860076EC(u8 *arg0) {
    u8 *ptr;
    s32 n;
    s32 i;
    u8 *list[4];
    s32 j;
    u8 *t;

    n = 0;
    for (j = 0; j < 4; j++) {
        ptr = (u8 *)arg0;
        ptr += ((*(s8 *)((u8 *)arg0 + 0x75C1) + j) % 4) * 0x1998;
        if (F47P(ptr)->inputCallback != NULL) { list[n++] = ptr; }
    }

    for (i = 0; i < n - 1; i++) {
        for (j = n - 1; j > i; j--) {
            if (*(s32 *)(list[j - 1] + 0x1814) < *(s32 *)(list[j] + 0x1814)) {
                t = list[j];
                list[j] = list[j - 1];
                list[j - 1] = t;
            }
        }
    }
    for (j = 0; j < n; j++) {
        F47P(list[j])->record = (void *)&D_8600D2CC[*(s8 *)(((u8 *)gF47.session) + 0x2181)][*(s32 *)((u8 *)D_8600D800 + (n - 1) * 16 + j * 4)]; // PORT: the host record pointer (N64 +0x1894; 8 bytes there would overwrite +0x1898)
    }
}
/* mkdraft:func_860076EC end */
