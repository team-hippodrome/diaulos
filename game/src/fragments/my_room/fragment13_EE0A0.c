#include "global.h"
#include "fragment13.h"
#include "72540.h"
#include "3FBE0.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
// PORT: ModelRenderer_ClearDisplayObject is declared in port_types.h



struct S1_MainPoolState;
extern struct S1_unk_D_86002F58_004_000 *GeoNode_CreateModelPart(struct S1_MainPoolState *, void *, s16, Vec3f *, Vec3s *, Vec3f *);
extern Vec3f D_82407350;
extern Vec3s D_8240735C;
extern Vec3f D_82407364;
void func_82400020(Fragment13RoomParts *arg0) { // PORT: typed (were N64 byte offsets)
    s32 i;
    Vec3f position;
    Vec3s rotation;
    Vec3f scale;

    position = D_82407350;
    rotation = D_8240735C;
    scale = D_82407364;
    for (i = 0; i < 8; i++) {
        GeoNode_CreateModelPart(NULL, &arg0->parts[i], -1, &position, &rotation, &scale);
    }
    arg0->unk_CA8 = NULL;
}

// PORT: ModelRenderer_AttachDisplayObject is declared in port_types.h
void func_82400108(Fragment13RoomParts *arg0) { // PORT: typed (was an s32 walked by 0x168)
    s32 i;

    for (i = 0; i < 8; i++) {
        ModelRenderer_AttachDisplayObject(&arg0->parts[i]);
    }
}

extern void Model_InitDisplayObject(u8 *node, s16 animation, s16 model, void *data);// PORT: as defined in game/src/3FBE0.c
// PORT: arg0 is a model part; the N64 offsets 0x24 / 0x30 are its position and scale (host offsets differ).
void func_82400154(u8 *arg0, void *arg1, void *arg2, f32 arg3, s32 arg4, s16 arg5) {
    Vec3f *src = (Vec3f *)arg2;
    S1_unk_D_86002F58_004_000 *dst = (S1_unk_D_86002F58_004_000 *)arg0;
    Model_InitDisplayObject(arg0, arg5, -1, arg1);
    dst->unk_024.x = src->x;
    dst->unk_024.y = src->y;
    dst->unk_024.z = src->z;
    dst->unk_030.x = arg3;
    dst->unk_030.y = arg3;
    dst->unk_030.z = arg3;
}

/* mkdraft:func_824001C0 begin */
// PORT: D_82407370 is declared in fragment13.h (eight host-layout spots)

void func_824001C0(Fragment13RoomParts *arg0, u8 *arg1, s32 arg2, s32 arg3, s32 arg4, void *arg5) { // PORT: typed
    /* Declaration order is load-bearing: IDO 7.1 stores the 12-byte struct copy at
       sp+0x70 (target) when `scale` precedes `local` here, and at sp+0x74 when
       `local` is the first declaration. Both frames are -0x80. */
    f32 scale;
    Unk12 local;
    s32 i;
    s32 cond;
    void *ret; // PORT: a model (was s32)
    s32 val;
    u8 *ca8;
    s32 *p;

    local = *(Unk12 *)D_82408BC0;

    for (i = 0; i < 8; i++) {
        ModelRenderer_ClearDisplayObject(&arg0->parts[i]);
    }
    ca8 = arg0->unk_CA8;
    if (ca8 != NULL) {
        ModelRenderer_ClearDisplayObject(ca8);
    }

    scale = 1.0f;
    p = (s32 *)(arg1 + 0x1C);
    for (i = 7; i >= 0; i--) {
        val = *p;
        cond = (val >= 0);
        if (cond) {
            cond = (val < D_82407370[i].count);
        }
        if (cond) {
            ret = func_80071ADC(arg5, Fragment13_ItemWord(&D_82407370[i].items[p[0]], 0)); // PORT: N64 byte order
        } else {
            ret = func_80071ADC(arg5, 1);
        }
        if (arg0->unk_CA8 && arg2 == i) {
            if (cond) {
                if (arg3 != 0 || arg4 == 0) {
                    func_82400154((u8 *)&arg0->parts[i], ret, &D_82407370[i], scale, 1, 0);
                } else {
                    func_82400154(arg0->unk_CA8, ret, &D_82407370[i], scale, 0, 1);
                    ((S1_unk_D_86002F58_004_000 *)arg0->unk_CA8)->unk_01E.y = 0; // PORT: was +0x20
                }
            } else if (arg4) {
                func_82400154(arg0->unk_CA8, ret, &D_82407370[i].placeholderPosition,
                              D_82407370[i].placeholderScale, 0, 1); // PORT: by field (the floats were lifted as bytes)
                ((S1_unk_D_86002F58_004_000 *)arg0->unk_CA8)->unk_01E.y = arg0->unk_CAC; // PORT: was +0x20
            }
        } else if (cond) {
            func_82400154((u8 *)&arg0->parts[i], ret, &D_82407370[i], scale, 1, 0);
        }
        p--;
    }
}
/* mkdraft:func_824001C0 end */

void func_82400438(Fragment13RoomParts *arg0) {
    arg0->unk_CAC += func_82403F10() * D_82408BD8 / 48.0f;
}

void *func_82400520(void *arg0, void *arg1) {
    void *target = ((S1_GraphNode *)arg1)->unk_14; // PORT: node data (was N64 +0x14)
    if (arg0) { }
    ((Fragment13RoomParts *)target)->unk_CA8 = arg1; // PORT: typed (was +0xCA8)
    return target;
  }
